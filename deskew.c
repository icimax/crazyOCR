#include "deskew.h"
#include "decoupage.h"
#include "preprocess.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PREVIEW_LIMIT 600
#define ANGLE_STEPS 180
#define PI_VALUE 3.14159265358979323846

typedef struct {
    double x;
    double y;
} Point;

typedef struct {
    Point *points;
    size_t count;
    double *horizontal;
    double *vertical;
    int length;
    double line_threshold;
} Analysis;

static double wrap_angle(double angle) {
    while (angle < -45.0)
        angle += 90.0;
    while (angle >= 45.0)
        angle -= 90.0;
    return angle;
}

static SDL_Surface *preview_copy(SDL_Surface *image) {
    int largest = image->w;
    if (image->h > largest)
        largest = image->h;
    if (largest <= PREVIEW_LIMIT)
        return SDL_ConvertSurface(image, image->format, 0);

    double scale = (double)PREVIEW_LIMIT / largest;
    int width = (int)(image->w * scale + 0.5);
    int height = (int)(image->h * scale + 0.5);

    if (width < 8 || height < 8) {
        SDL_SetError("Image is too narrow for deskew");
        return NULL;
    }

    return resize(image, width, height);
}

static void vote(double *bins, int length, double position) {
    int index = (int)floor(position);
    double fraction = position - index;

    if (index >= 0 && index + 1 < length) {
        bins[index] += 1.0 - fraction;
        bins[index + 1] += fraction;
    }
}

static void accumulate(Analysis *a, double angle) {
    double radians = angle * PI_VALUE / 180.0;
    double s = sin(radians);
    double c = cos(radians);
    double offset = a->length / 2.0;

    memset(a->horizontal, 0, (size_t)a->length * sizeof(double));
    memset(a->vertical, 0, (size_t)a->length * sizeof(double));

    for (size_t i = 0; i < a->count; i++) {
        vote(a->horizontal, a->length,
             s * a->points[i].x + c * a->points[i].y + offset);
        vote(a->vertical, a->length,
             c * a->points[i].x - s * a->points[i].y + offset);
    }
}

static double line_score(const double *bins, int length, double threshold) {
    int selected[6];
    int count = 0;
    double total = 0.0;

    for (int peak = 0; peak < 6; peak++) {
        int best = -1;
        double value = threshold;

        for (int i = 1; i + 1 < length; i++) {
            int separated = 1;

            for (int j = 0; j < count; j++) {
                if (abs(i - selected[j]) < 5)
                    separated = 0;
            }

            if (separated && bins[i] > value) {
                best = i;
                value = bins[i];
            }
        }

        if (best < 0)
            break;

        selected[count++] = best;
        total += value * value;
    }

    if (count < 2)
        return 0.0;

    return total;
}

static void scores(Analysis *a, double angle, double *hough, double *text) {
    accumulate(a, angle);
    *text = 0.0;

    for (int i = 0; i < a->length; i++) {
        *text += a->horizontal[i] * a->horizontal[i];
        *text += a->vertical[i] * a->vertical[i];
    }

    double horizontal = line_score(a->horizontal, a->length, a->line_threshold);
    double vertical = line_score(a->vertical, a->length, a->line_threshold);

    *hough = fmin(horizontal, vertical);
}

static int choose_peak(const double *values) {
    int best = 0;
    double mean = 0.0;
    double other = 0.0;

    for (int i = 0; i < ANGLE_STEPS; i++) {
        mean += values[i] / ANGLE_STEPS;

        if (values[i] > values[best])
            best = i;
    }

    for (int i = 0; i < ANGLE_STEPS; i++) {
        int distance = abs(i - best);

        if (distance > ANGLE_STEPS / 2)
            distance = ANGLE_STEPS - distance;

        if (distance >= 6 && values[i] > other)
            other = values[i];
    }

    if (mean <= 0.0 || values[best] < 1.08 * mean ||
        values[best] < 1.025 * other)
        return -1;

    return best;
}

static void analysis_clear(Analysis *a) {
    free(a->points);
    free(a->horizontal);
    free(a->vertical);
}

static int valid_image(SDL_Surface *image) {
    if (!image || !image->format || !image->pixels || image->w < 8 ||
        image->h < 8 || image->format->BytesPerPixel != 4 ||
        SDL_MUSTLOCK(image) || image->locked) {
        return SDL_SetError("Deskew requires an unlocked 32-bit image");
    }

    if ((double)image->w * image->h > 16000000.0)
        return SDL_SetError("Deskew image exceeds 16 million pixels");

    return 0;
}

static int detect_angle(SDL_Surface *small, double *correction) {
    size_t capacity = (size_t)small->w * small->h;
    Analysis a = {0};

    a.length = (int)ceil(hypot(small->w, small->h)) + 4;
    a.line_threshold = fmax(12.0, 0.20 * fmin(small->w, small->h));
    a.points = malloc(capacity * sizeof(*a.points));
    a.horizontal = calloc((size_t)a.length, sizeof(double));
    a.vertical = calloc((size_t)a.length, sizeof(double));

    if (!a.points || !a.horizontal || !a.vertical) {
        analysis_clear(&a);
        return SDL_SetError("Cannot allocate deskew analysis");
    }

    for (int y = 0; y < small->h; y++) {
        for (int x = 0; x < small->w; x++) {
            if (get_gray(small, x, y) < 128) {
                a.points[a.count].x = x - (small->w - 1) / 2.0;
                a.points[a.count].y = y - (small->h - 1) / 2.0;
                a.count++;
            }
        }
    }

    if (a.count < 40 || a.count > capacity / 2) {
        analysis_clear(&a);
        return SDL_SetError("Deskew needs dark content on light background");
    }

    double hough[ANGLE_STEPS];
    double text[ANGLE_STEPS];

    for (int i = 0; i < ANGLE_STEPS; i++)
        scores(&a, -45.0 + 0.5 * i, &hough[i], &text[i]);

    int best = choose_peak(hough);
    int use_projection = 0;
    const double *values = hough;

    if (best < 0) {
        best = choose_peak(text);
        use_projection = 1;
        values = text;
    }

    if (best < 0) {
        analysis_clear(&a);
        return SDL_SetError("No unambiguous angle; use manual rotation");
    }

    double angle = -45.0 + 0.5 * best;
    double best_score = values[best];
    double coarse = angle;

    for (int i = -10; i <= 10; i++) {
        double candidate = wrap_angle(coarse + 0.05 * i);
        double line_value;
        double text_value;

        scores(&a, candidate, &line_value, &text_value);

        double value = line_value;

        if (use_projection)
            value = text_value;

        if (value > best_score) {
            best_score = value;
            angle = candidate;
        }
    }

    analysis_clear(&a);

    if (fabs(angle) < 0.10)
        angle = 0.0;

    *correction = angle;
    return 0;
}

SDL_Surface *deskew_apply(SDL_Surface *input, double *correction) {
    if (!correction) {
        SDL_SetError("Missing correction output");
        return NULL;
    }

    *correction = 0.0;

    if (valid_image(input) != 0)
        return NULL;

    SDL_Surface *gray = SDL_ConvertSurface(input, input->format, 0);

    if (!gray)
        return NULL;

    grayscale(gray);

    SDL_Surface *binary = preview_copy(gray);

    if (!binary) {
        SDL_FreeSurface(gray);
        return NULL;
    }

    unsigned long histogram[256];

    compute_histogram(binary, histogram);
    black_or_white(binary, otsu_method(binary, histogram));

    int status = detect_angle(binary, correction);

    SDL_FreeSurface(binary);

    if (status != 0) {
        SDL_FreeSurface(gray);
        return NULL;
    }

    if (*correction == 0.0)
        return gray;

    SDL_Surface *output = rotate(gray, *correction, 255);

    SDL_FreeSurface(gray);
    return output;
}