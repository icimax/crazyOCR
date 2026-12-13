#include "pipeline.h"
#include "deskew.h"
#include "preprocess.h"
#include <errno.h>
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <stdlib.h>

static gboolean fail(GError **error, const char *message) {
    g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, message);
    return FALSE;
}

static SDL_Surface *to_surface(GdkPixbuf *image, GError **error) {
    int width = gdk_pixbuf_get_width(image);
    int height = gdk_pixbuf_get_height(image);
    if ((guint64)width * height > 16000000) {
        fail(error, "Image exceeds the 16-million-pixel processing limit.");
        return NULL;
    }
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) {
        fail(error, SDL_GetError());
        return NULL;
    }
    int stride = gdk_pixbuf_get_rowstride(image);
    int channels = gdk_pixbuf_get_n_channels(image);
    const guchar *pixels = gdk_pixbuf_read_pixels(image);
    for (int y = 0; y < height; y++) {
        const guchar *row = pixels + (gsize)y * stride;
        for (int x = 0; x < width; x++) {
            const guchar *pixel = row + x * channels;
            unsigned int alpha = 255;
            if (channels == 4)
                alpha = pixel[3];
            Uint8 r = (pixel[0] * alpha + 255 * (255 - alpha)) / 255;
            Uint8 g = (pixel[1] * alpha + 255 * (255 - alpha)) / 255;
            Uint8 b = (pixel[2] * alpha + 255 * (255 - alpha)) / 255;
            set_pixel(surface, x, y, SDL_MapRGB(surface->format, r, g, b));
        }
    }
    return surface;
}
int stage_of(int status) {
    switch (status) {
    case LAYOUT_ERR_WORDS:
        return 3;
    case LAYOUT_ERR_CELLS:
        return 2;
    case LAYOUT_ERR_GRID:
        return 1;
    default:
        return 0;
    }
}

const char *layout_message(int status) {
    switch (status) {
    case LAYOUT_ERR_WORDS:
        return "Grid detected, but the word list was not found.";
    case LAYOUT_ERR_CELLS:
        return "Grid region found, but its cells were not detected.";
    case LAYOUT_ERR_MEM:
        return "Not enough memory to analyze the image.";
    default:
        return "Grid region not detected.";
    }
}
int try_layout(SDL_Surface *gray, int local, SDL_Surface **bin,
               struct layout *layout, SDL_Surface **work, double *extra) {
    *bin = SDL_ConvertSurface(gray, gray->format, 0);
    if (!*bin)
        return LAYOUT_ERR_MEM;
    if (binarize(*bin, local) != 0)
        return LAYOUT_ERR_MEM;
    remove_small_components(*bin, auto_min_area(*bin), 0);
    remove_small_components(*bin, 3, 1);
    return analyze_layout_retry(*bin, local, layout, work, extra);
}

gboolean ocr_pipeline_build(GdkPixbuf *image, OcrPipeline *out,
                            GError **error) {
    SDL_Surface *gray = to_surface(image, error);
    if (!gray)
        return FALSE;
    out->original = SDL_ConvertSurface(gray, gray->format, 0);
    if (!out->original) {
        SDL_FreeSurface(gray);
        return fail(error, "Cannot copy the input image.");
    }
    view_map_init(&out->map);
    grayscale(gray);

    double found = 0.0;
    SDL_Surface *straight = deskew_apply(gray, &found);
    if (straight) {
        view_map_add(&out->map, found, gray, straight);
        SDL_FreeSurface(gray);
        gray = straight;
    }

    SDL_Surface *first = NULL;
    SDL_Surface *bin = NULL;
    SDL_Surface *work = NULL;
    double extra = 0.0;
    int status = LAYOUT_ERR_GRID;
    int best = LAYOUT_ERR_GRID;
    for (int local = 0; local <= 1; local++) {
        status = try_layout(gray, local, &bin, &out->layout, &work, &extra);
        if (status == LAYOUT_OK)
            break;
        if (stage_of(status) > stage_of(best))
            best = status;
        if (!first)
            first = bin;
        else
            SDL_FreeSurface(bin);
        bin = NULL;
    }
    SDL_FreeSurface(gray);
    if (status != LAYOUT_OK) {
        out->binary = first;
        return fail(error, layout_message(best));
    }
    view_map_add(&out->map, extra, bin, work);
    SDL_FreeSurface(bin);
    SDL_FreeSurface(first);
    out->binary = work;
    out->grid = work;
    out->word_list = work;
    out->cells = out->layout.cells;
    out->words = out->layout.words;
    out->grid_found = TRUE;
    out->words_found = TRUE;
    return TRUE;
}
GdkPixbuf *ocr_pipeline_draw_solution(OcrPipeline *pipeline,
                                      const struct found_word *found,
                                      size_t count) {
    SDL_Surface *surface = pipeline->original;
    if (!surface || !pipeline->grid_found)
        return NULL;
    if (draw_solution(surface, &pipeline->map, &pipeline->layout, found,
                      count) != 0)
        return NULL;
    GdkPixbuf *image =
        gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, surface->w, surface->h);
    if (!image)
        return NULL;
    int stride = gdk_pixbuf_get_rowstride(image);
    guchar *pixels = gdk_pixbuf_get_pixels(image);
    for (int y = 0; y < surface->h; y++) {
        guchar *row = pixels + (gsize)y * stride;
        for (int x = 0; x < surface->w; x++) {
            Uint8 r, g, b;
            SDL_GetRGB(get_pixel(surface, x, y), surface->format, &r, &g, &b);
            row[3 * x] = r;
            row[3 * x + 1] = g;
            row[3 * x + 2] = b;
        }
    }
    return image;
}

GdkPixbuf *surface_preview(SDL_Surface *surface) {
    if (!surface)
        return NULL;
    GdkPixbuf *image =
        gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, surface->w, surface->h);
    if (!image)
        return NULL;
    int stride = gdk_pixbuf_get_rowstride(image);
    guchar *pixels = gdk_pixbuf_get_pixels(image);
    for (int y = 0; y < surface->h; y++) {
        guchar *row = pixels + (gsize)y * stride;
        for (int x = 0; x < surface->w; x++) {
            Uint8 value = get_gray(surface, x, y);
            row[3 * x] = value;
            row[3 * x + 1] = value;
            row[3 * x + 2] = value;
        }
    }
    return image;
}
GdkPixbuf *ocr_pipeline_preview(const OcrPipeline *pipeline) {
    return surface_preview(pipeline->binary);
}

void ocr_pipeline_clear(OcrPipeline *pipeline) {
    SDL_FreeSurface(pipeline->binary);
    SDL_FreeSurface(pipeline->original);
    layout_free(&pipeline->layout);
    *pipeline = (OcrPipeline){0};
}
GdkPixbuf *ocr_pipeline_rotate(GdkPixbuf *image, double *correction,
                               GError **error) {
    SDL_Surface *source = to_surface(image, error);
    if (!source)
        return NULL;
    grayscale(source);
    SDL_Surface *straight = deskew_apply(source, correction);
    SDL_FreeSurface(source);
    if (!straight) {
        fail(error, SDL_GetError());
        return NULL;
    }
    GdkPixbuf *preview = surface_preview(straight);
    SDL_FreeSurface(straight);
    if (!preview)
        fail(error, "Cannot allocate rotated preview.");
    return preview;
}
#define LETTER_IMAGE_SIZE 28

gboolean ocr_pipeline_save_letters(const OcrPipeline *pipeline,
                                   char **directory, GError **error) {
    *directory = NULL;
    if (!pipeline->grid_found || !pipeline->words_found)
        return fail(error, "Detect grid cells and words before splitting.");

    char *cwd = g_get_current_dir();
    char *root = g_build_filename(cwd, "output", NULL);
    g_free(cwd);
    if (g_mkdir_with_parents(root, 0755) != 0) {
        int code = errno;
        g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(code),
                    "Cannot create %s: %s", root, g_strerror(code));
        g_free(root);
        return FALSE;
    }
    char *path = g_build_filename(root, "letters-XXXXXX", NULL);
    g_free(root);
    if (!g_mkdtemp(path)) {
        int code = errno;
        g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(code),
                    "Cannot create letter directory: %s", g_strerror(code));
        g_free(path);
        return FALSE;
    }
    *directory = path;
    SDL_ClearError();
    if (save_letters(path, pipeline->grid, &pipeline->cells,
                     pipeline->word_list, &pipeline->words,
                     LETTER_IMAGE_SIZE) < 0) {
        const char *detail = SDL_GetError();
        if (!detail || !*detail)
            detail = "Letter extraction or splitting failed";
        g_set_error(error, G_IO_ERROR, G_IO_ERROR_FAILED,
                    "%s. Partial output may remain in %s", detail, path);
        return FALSE;
    }
    return TRUE;
}
