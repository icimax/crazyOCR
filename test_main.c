#include "decoupage.h"
#include "preprocess.h"
#include "deskew.h"
#include "display.h"
#include <err.h>
#include <math.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef LETTER_SIZE
#define LETTER_SIZE 28
#endif

static int failures = 0;

static void check(const char *name, int ok)
{
    printf("  [%s] %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok)
    {
        failures++;
    }
}

static SDL_Surface *new_image(int w, int h, Uint8 gray)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(
        0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (s == NULL)
    {
        errx(1, "%s", SDL_GetError());
    }
    SDL_FillRect(s, NULL, SDL_MapRGB(s->format, gray, gray, gray));
    return s;
}

static void fill_rect(SDL_Surface *s, int x, int y, int w, int h, Uint8 g)
{
    Uint32 c = SDL_MapRGB(s->format, g, g, g);
    for (int yy = 0; yy < h; yy++)
    {
        for (int xx = 0; xx < w; xx++)
        {
            set_pixel(s, x + xx, y + yy, c);
        }
    }
}

static long count_black(SDL_Surface *s)
{
    long n = 0;
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            if (get_gray(s, x, y) == 0)
            {
                n++;
            }
        }
    }
    return n;
}

static int is_binary(SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            Uint8 g = get_gray(s, x, y);
            if (g != 0 && g != 255)
            {
                return 0;
            }
        }
    }
    return 1;
}

static size_t count_blank(const float *v, size_t n_vec)
{
    size_t n = (size_t)LETTER_SIZE * LETTER_SIZE;
    size_t blank = 0;
    for (size_t i = 0; i < n_vec; i++)
    {
        float sum = 0;
        for (size_t j = 0; j < n; j++)
        {
            sum += v[i * n + j];
        }
        if (sum == 0)
        {
            blank++;
        }
    }
    return blank;
}

/* ------------------------------------------------------------------ */
/* Self-tests on synthetic images                                      */
/* ------------------------------------------------------------------ */

static void test_resize(void)
{
    printf("resize (area averaging)\n");
    SDL_Surface *s = new_image(100, 100, 255);
    fill_rect(s, 10, 10, 10, 10, 0);
    SDL_Surface *r = resize(s, 10, 10);
    check("resize returns a surface", r != NULL);
    if (r != NULL)
    {
        long others = 0;
        for (int y = 0; y < 10; y++)
        {
            for (int x = 0; x < 10; x++)
            {
                if ((x != 1 || y != 1) && get_gray(r, x, y) != 255)
                {
                    others++;
                }
            }
        }
        check("aligned block gives one black pixel",
              get_gray(r, 1, 1) == 0 && others == 0);
        SDL_FreeSurface(r);
    }
    SDL_FreeSurface(s);

    s = new_image(100, 100, 255);
    fill_rect(s, 5, 5, 10, 10, 0);
    r = resize(s, 10, 10);
    if (r != NULL)
    {
        int ok = 1;
        for (int y = 0; y < 2; y++)
        {
            for (int x = 0; x < 2; x++)
            {
                ok = ok && abs((int)get_gray(r, x, y) - 191) <= 1;
            }
        }
        check("shifted block gives four pixels at 191", ok);
        SDL_FreeSurface(r);
    }
    SDL_FreeSurface(s);
}

static void test_binarize(void)
{
    printf("binarize\n");
    SDL_Surface *s = new_image(60, 60, 255);
    Uint32 red = SDL_MapRGB(s->format, 255, 0, 0);
    for (int y = 20; y < 30; y++)
    {
        for (int x = 20; x < 30; x++)
        {
            set_pixel(s, x, y, red);
        }
    }
    binarize(s, 0);
    check("red text becomes black (Otsu)",
          get_gray(s, 25, 25) == 0 && get_gray(s, 5, 5) == 255);
    check("Otsu result is strictly binary", is_binary(s));
    SDL_FreeSurface(s);

    SDL_Surface *g = new_image(100, 100, 0);
    for (int y = 0; y < 100; y++)
    {
        for (int x = 0; x < 100; x++)
        {
            Uint8 v = (Uint8)(100 + x * 120 / 99);
            set_pixel(g, x, y, SDL_MapRGB(g->format, v, v, v));
        }
    }
    for (int y = 47; y < 53; y++)
    {
        for (int x = 47; x < 53; x++)
        {
            Uint8 v = (Uint8)(get_gray(g, x, y) - 70);
            set_pixel(g, x, y, SDL_MapRGB(g->format, v, v, v));
        }
    }
    binarize(g, 1);
    check("Sauvola result is strictly binary", is_binary(g));
    check("Sauvola keeps a dark mark on a gradient",
          get_gray(g, 50, 50) == 0);
    check("Sauvola leaves the gradient background white",
          get_gray(g, 10, 10) == 255 && get_gray(g, 90, 90) == 255);
    SDL_FreeSurface(g);
}

static void test_remove_small(void)
{
    printf("remove_small_components\n");
    SDL_Surface *s = new_image(100, 100, 255);
    fill_rect(s, 5, 5, 2, 2, 0);
    fill_rect(s, 50, 50, 20, 20, 0);
    remove_small_components(s, 10, 0);
    check("small speck removed", get_gray(s, 5, 5) == 255);
    check("big block kept untouched", count_black(s) == 400);
    fill_rect(s, 60, 60, 1, 1, 255);
    remove_small_components(s, 3, 1);
    check("white pinhole filled (inverted pass)", get_gray(s, 60, 60) == 0);
    check("block is whole again", count_black(s) == 400);
    SDL_FreeSurface(s);
}

/* 6x6 bordered grid of solid blocks, plus 3 words of 4 blocks. */
static SDL_Surface *make_puzzle(void)
{
    SDL_Surface *s = new_image(500, 350, 255);
    for (int k = 0; k <= 6; k++)
    {
        fill_rect(s, 50, 50 + 40 * k, 241, 1, 0);
        fill_rect(s, 50 + 40 * k, 50, 1, 241, 0);
    }
    for (int r = 0; r < 6; r++)
    {
        for (int c = 0; c < 6; c++)
        {
            fill_rect(s, 50 + 40 * c + 13, 50 + 40 * r + 9, 14, 22, 0);
        }
    }
    for (int w = 0; w < 3; w++)
    {
        for (int k = 0; k < 4; k++)
        {
            fill_rect(s, 350 + 14 * k, 60 + 40 * w, 10, 16, 0);
        }
    }
    return s;
}

static void test_layout(void)
{
    printf("layout on a synthetic puzzle\n");
    SDL_Surface *s = make_puzzle();
    struct layout lay;
    int st = analyze_layout(s, &lay);
    check("analyze_layout returns LAYOUT_OK", st == LAYOUT_OK);
    if (st != LAYOUT_OK)
    {
        printf("    status code: %d\n", st);
        SDL_FreeSurface(s);
        return;
    }
    check("grid is 6 rows x 6 cols",
          lay.cells.rows == 6 && lay.cells.cols == 6);
    int ok = lay.cells.rows == 6 && lay.cells.cols == 6;
    for (int r = 0; ok && r < 6; r++)
    {
        for (int c = 0; c < 6; c++)
        {
            const struct box *b = lay.cells.cells + r * lay.cells.cols + c;
            int dx = 2 * b->x + b->w - 2 * (50 + 40 * c + 20);
            int dy = 2 * b->y + b->h - 2 * (50 + 40 * r + 20);
            if (abs(dx) > 4 || abs(dy) > 4)
            {
                ok = 0;
            }
        }
    }
    check("every cell is centered on its letter (+-2 px)", ok);
    check("word list has 3 words", lay.words.len == 3);
    ok = lay.words.len == 3 && lay.letters != NULL;
    for (size_t i = 0; ok && i < lay.words.len; i++)
    {
        ok = lay.letters[i].len == 4;
    }
    check("each word has 4 letters", ok);
    check("debug overlay saved",
          draw_layout_debug(s, &lay, "selftest_debug.bmp") == 0);

    float *g = grid_vectors(s, &lay.cells, LETTER_SIZE);
    check("grid_vectors returns data", g != NULL);
    if (g != NULL)
    {
        size_t total = (size_t)lay.cells.rows * lay.cells.cols;
        check("no blank grid vector", count_blank(g, total) == 0);
        free(g);
    }
    struct word_vectors *wv = NULL;
    int err = word_vectors_build(s, &lay.words, LETTER_SIZE, &wv);
    check("word_vectors_build works", err == 0 && wv != NULL);
    if (err == 0 && wv != NULL)
    {
        ok = 1;
        for (size_t i = 0; i < lay.words.len; i++)
        {
            ok = ok && wv[i].nletters == 4
                && count_blank(wv[i].data, wv[i].nletters) == 0;
        }
        check("4 non-blank letter vectors per word", ok);
        word_vectors_free(wv, lay.words.len);
    }
    check("save_letters writes the files",
          save_letters("selftest_letters", s, &lay.cells, s, &lay.words,
                       LETTER_SIZE) == 0);
    layout_free(&lay);

    struct layout l2;
    SDL_Surface *work = NULL;
    double extra = 1.0;
    st = analyze_layout_retry(s, 0, &l2, &work, &extra);
    check("retry on a clean image: OK with no correction",
          st == LAYOUT_OK && work != NULL && extra == 0.0);
    if (st == LAYOUT_OK)
    {
        layout_free(&l2);
    }
    SDL_FreeSurface(work);

    SDL_Surface *t = rotate(s, 1.0, 255);
    if (t != NULL)
    {
        binarize(t, 0);
        work = NULL;
        st = analyze_layout_retry(t, 0, &l2, &work, &extra);
        printf("  [INFO] image tilted by 1 degree: status %d, "
               "correction %.1f\n", st, extra);
        if (st == LAYOUT_OK)
        {
            layout_free(&l2);
        }
        SDL_FreeSurface(work);
        SDL_FreeSurface(t);
    }
    SDL_FreeSurface(s);
}

static void test_borderless(void)
{
    printf("borderless grid (no lines at all)\n");
    SDL_Surface *s = new_image(500, 350, 255);
    for (int r = 0; r < 6; r++)
    {
        for (int c = 0; c < 6; c++)
        {
            fill_rect(s, 50 + 40 * c + 13, 50 + 40 * r + 9, 14, 22, 0);
        }
    }
    for (int w = 0; w < 3; w++)
    {
        for (int k = 0; k < 4; k++)
        {
            fill_rect(s, 350 + 14 * k, 60 + 40 * w, 10, 16, 0);
        }
    }
    struct layout lay;
    int st = analyze_layout(s, &lay);
    check("analyze_layout succeeds without borders", st == LAYOUT_OK);
    if (st == LAYOUT_OK)
    {
        check("grid box contains the 36 letters only",
              lay.grid.x <= 63 && lay.grid.x + lay.grid.w >= 277
              && lay.grid.y <= 59 && lay.grid.y + lay.grid.h >= 281
              && lay.grid.x + lay.grid.w < 340);
        check("6 rows x 6 cols",
              lay.cells.rows == 6 && lay.cells.cols == 6);
        check("word list has 3 words", lay.words.len == 3);
        draw_layout_debug(s, &lay, "selftest_borderless.bmp");
        layout_free(&lay);
    }
    SDL_FreeSurface(s);
}

static void test_header_noise(void)
{
    printf("letter-like noise above a borderless grid\n");
    SDL_Surface *s = new_image(500, 600, 255);
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            fill_rect(s, 50 + 40 * c + 13, 200 + 40 * r + 9, 14, 22, 0);
        }
    }
    for (int k = 0; k < 3; k++)
    {
        fill_rect(s, 120 + 90 * k, 125, 14, 22, 0);
        fill_rect(s, 150 + 90 * k, 167, 14, 22, 0);
    }
    for (int w = 0; w < 3; w++)
    {
        for (int k = 0; k < 4; k++)
        {
            fill_rect(s, 430 + 14 * k, 230 + 40 * w, 10, 16, 0);
        }
    }
    struct layout lay;
    int st = analyze_layout(s, &lay);
    check("analyze_layout succeeds with noise above the grid",
          st == LAYOUT_OK);
    if (st == LAYOUT_OK)
    {
        check("grid box starts below the noise", lay.grid.y >= 190);
        check("8 rows x 8 cols",
              lay.cells.rows == 8 && lay.cells.cols == 8);
        layout_free(&lay);
    }
    SDL_FreeSurface(s);
}

static void test_columns(void)
{
    printf("word list in two columns\n");
    SDL_Surface *s = new_image(600, 350, 255);
    for (int r = 0; r < 6; r++)
    {
        for (int c = 0; c < 6; c++)
        {
            fill_rect(s, 50 + 40 * c + 13, 50 + 40 * r + 9, 14, 22, 0);
        }
    }
    for (int col = 0; col < 2; col++)
    {
        for (int w = 0; w < 3; w++)
        {
            for (int k = 0; k < 4; k++)
            {
                fill_rect(s, 350 + 100 * col + 14 * k, 60 + 40 * w,
                          10, 16, 0);
            }
        }
    }
    struct layout lay;
    int st = analyze_layout(s, &lay);
    check("analyze_layout succeeds with two list columns", st == LAYOUT_OK);
    if (st == LAYOUT_OK)
    {
        check("6 words", lay.words.len == 6);
        int ok = lay.words.len == 6 && lay.letters != NULL;
        for (size_t i = 0; ok && i < lay.words.len; i++)
        {
            ok = lay.letters[i].len == 4;
        }
        check("each word has 4 letters", ok);
        check("words come column by column",
              lay.words.len == 6 && lay.words.items[2].x < 400
              && lay.words.items[3].x > 440);
        draw_layout_debug(s, &lay, "selftest_columns.bmp");
        layout_free(&lay);
    }
    SDL_FreeSurface(s);
}

static void test_checkboxes(void)
{
    printf("word list with a checkbox before each word\n");
    SDL_Surface *s = new_image(500, 350, 255);
    for (int r = 0; r < 6; r++)
    {
        for (int c = 0; c < 6; c++)
        {
            fill_rect(s, 50 + 40 * c + 13, 50 + 40 * r + 9, 14, 22, 0);
        }
    }
    for (int w = 0; w < 3; w++)
    {
        int y = 60 + 40 * w;
        fill_rect(s, 350, y + 2, 12, 12, 0);
        fill_rect(s, 351, y + 3, 10, 10, 255);
        for (int k = 0; k < 4; k++)
        {
            fill_rect(s, 366 + 14 * k, y, 10, 16, 0);
        }
    }
    struct layout lay;
    int st = analyze_layout(s, &lay);
    check("analyze_layout succeeds with checkboxes", st == LAYOUT_OK);
    if (st == LAYOUT_OK)
    {
        check("3 words", lay.words.len == 3);
        int ok = lay.words.len == 3 && lay.letters != NULL;
        for (size_t i = 0; ok && i < lay.words.len; i++)
        {
            ok = lay.letters[i].len == 4
                && lay.words.items[i].x >= 364;
        }
        check("checkbox removed: 4 letters, box starts at the 1st letter",
              ok);
        draw_layout_debug(s, &lay, "selftest_checkboxes.bmp");
        layout_free(&lay);
    }
    SDL_FreeSurface(s);
}

static int dark_centroid(SDL_Surface *s, double *cx, double *cy)
{
    double sx = 0;
    double sy = 0;
    double n = 0;
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            if (get_gray(s, x, y) < 128)
            {
                sx += x;
                sy += y;
                n++;
            }
        }
    }
    if (n == 0)
    {
        return -1;
    }
    *cx = sx / n;
    *cy = sy / n;
    return 0;
}

static void test_view_map(void)
{
    printf("mapping back to the original image\n");
    SDL_Surface *s = new_image(200, 120, 255);
    fill_rect(s, 148, 28, 5, 5, 0);
    SDL_Surface *r1 = rotate(s, 20.0, 255);
    SDL_Surface *r2 = r1 != NULL ? rotate(r1, -7.5, 255) : NULL;
    check("two rotations succeed", r2 != NULL);
    if (r2 != NULL)
    {
        double cx = 0;
        double cy = 0;
        double ox = 0;
        double oy = 0;
        int ok = dark_centroid(r2, &cx, &cy) == 0;
        struct view_map m;
        view_map_init(&m);
        view_map_add(&m, 20.0, s, r1);
        view_map_add(&m, -7.5, r1, r2);
        view_map_apply(&m, cx, cy, &ox, &oy);
        check("marked point maps back within 1.5 px",
              ok && fabs(ox - 150.0) <= 1.5 && fabs(oy - 30.0) <= 1.5);
    }
    SDL_FreeSurface(r2);
    SDL_FreeSurface(r1);
    SDL_FreeSurface(s);
}

static void test_capsule(void)
{
    printf("capsule drawing\n");
    SDL_Surface *s = new_image(100, 100, 255);
    draw_capsule(s, 20, 50, 80, 50, 15, 3, 255, 0, 0);
    Uint8 r;
    Uint8 g;
    Uint8 b;
    SDL_GetRGB(get_pixel(s, 50, 50), s->format, &r, &g, &b);
    check("inside is lightly tinted", r == 255 && g > 200 && g < 240);
    SDL_GetRGB(get_pixel(s, 50, 35), s->format, &r, &g, &b);
    check("outline is solid", r == 255 && g < 30 && b < 30);
    SDL_GetRGB(get_pixel(s, 5, 5), s->format, &r, &g, &b);
    check("far corner untouched", r == 255 && g == 255 && b == 255);
    SDL_FreeSurface(s);
}

static void test_failures(void)
{
    printf("failure handling (must never crash)\n");
    struct layout lay;
    SDL_Surface *s = new_image(200, 200, 255);
    int st = analyze_layout(s, &lay);
    check("white image gives an error", st != LAYOUT_OK);
    if (st == LAYOUT_OK)
    {
        layout_free(&lay);
    }
    SDL_FreeSurface(s);

    s = new_image(200, 200, 0);
    st = analyze_layout(s, &lay);
    check("black image gives an error", st != LAYOUT_OK);
    if (st == LAYOUT_OK)
    {
        layout_free(&lay);
    }
    SDL_FreeSurface(s);

    s = new_image(300, 300, 255);
    srand(1);
    for (int i = 0; i < 9000; i++)
    {
        set_pixel(s, rand() % 300, rand() % 300,
                  SDL_MapRGB(s->format, 0, 0, 0));
    }
    st = analyze_layout(s, &lay);
    printf("  [INFO] random noise: status %d\n", st);
    check("random noise handled without crash", 1);
    if (st == LAYOUT_OK)
    {
        layout_free(&lay);
    }
    SDL_FreeSurface(s);
}

static int run_selftest(void)
{
    test_resize();
    test_binarize();
    test_remove_small();
    test_layout();
    test_borderless();
    test_header_noise();
    test_columns();
    test_checkboxes();
    test_view_map();
    test_capsule();
    test_failures();
    printf("\n%s (%d failure(s))\n",
           failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
    return failures ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* Full pipeline on a real image                                       */
/* ------------------------------------------------------------------ */

static int run_image(const char *path, int local, double angle, int deskew,
                     int clean, const char *outdir)
{
    char buf[512];
    SDL_Surface *img = load_sdl_image(path);
    printf("loaded %s: %dx%d\n", path, img->w, img->h);
    SDL_Surface *orig = SDL_ConvertSurface(img, img->format, 0);
    struct view_map map;
    view_map_init(&map);
    grayscale(img);
    if (angle != 0.0)
    {
        SDL_Surface *r = rotate(img, angle, 255);
        if (r == NULL)
        {
            errx(1, "rotation failed");
        }
        view_map_add(&map, angle, img, r);
        SDL_FreeSurface(img);
        img = r;
        printf("manual rotation: %.2f degrees\n", angle);
    }
    else if (deskew)
    {
        double found = 0.0;
        SDL_Surface *d = deskew_apply(img, &found);
        if (d == NULL)
        {
            printf("automatic deskew skipped: %s\n", SDL_GetError());
        }
        else
        {
            view_map_add(&map, found, img, d);
            SDL_FreeSurface(img);
            img = d;
            printf("automatic deskew: %.2f degrees\n", found);
        }
    }
    if (binarize(img, local) != 0)
    {
        errx(1, "binarization failed");
    }
    printf("binarization: %s\n", local ? "Sauvola (local)" : "Otsu (global)");
    if (clean)
    {
        int min_area = auto_min_area(img);
        remove_small_components(img, min_area, 0);
        remove_small_components(img, 3, 1);
        printf("cleaning: speck limit %d px, pinhole limit 3 px\n", min_area);
    }
    if (mkdir(outdir, 0755) != 0 && errno != EEXIST)
    {
        errx(1, "cannot create %s", outdir);
    }
    snprintf(buf, sizeof(buf), "%s/binary.bmp", outdir);
    save_sdl_image(img, buf);
    printf("saved %s\n", buf);

    struct layout lay;
    SDL_Surface *work = NULL;
    double extra = 0.0;
    int st = analyze_layout_retry(img, local, &lay, &work, &extra);
    if (st != LAYOUT_OK)
    {
        printf("layout failed, code %d (-1 arg, -2 memory, -3 grid, "
               "-4 cells, -5 words)\n", st);
        SDL_FreeSurface(orig);
        SDL_FreeSurface(img);
        return 1;
    }
    printf("extra correction: %.1f degrees\n", extra);
    printf("grid box: x=%d y=%d w=%d h=%d\n",
           lay.grid.x, lay.grid.y, lay.grid.w, lay.grid.h);
    printf("cells: %d rows x %d cols\n", lay.cells.rows, lay.cells.cols);
    printf("list box: x=%d y=%d w=%d h=%d\n",
           lay.list.x, lay.list.y, lay.list.w, lay.list.h);
    printf("words: %zu\n", lay.words.len);
    for (size_t i = 0; i < lay.words.len; i++)
    {
        printf("  word %zu: %zu letters\n", i, lay.letters[i].len);
    }

    snprintf(buf, sizeof(buf), "%s/debug.bmp", outdir);
    if (draw_layout_debug(work, &lay, buf) == 0)
    {
        printf("saved overlay %s\n", buf);
    }
    snprintf(buf, sizeof(buf), "%s/letters", outdir);
    int skipped = save_letters(buf, work, &lay.cells, work, &lay.words,
                               LETTER_SIZE);
    if (skipped >= 0)
    {
        printf("saved letter images in %s (%d skipped: no ink)\n", buf,
               skipped);
    }
    else
    {
        printf("save_letters failed\n");
    }

    float *g = grid_vectors(work, &lay.cells, LETTER_SIZE);
    if (g != NULL)
    {
        size_t total = (size_t)lay.cells.rows * lay.cells.cols;
        printf("grid vectors: %zu cells, %zu blank\n", total,
               count_blank(g, total));
        free(g);
    }
    struct word_vectors *wv = NULL;
    if (word_vectors_build(work, &lay.words, LETTER_SIZE, &wv) == 0)
    {
        size_t letters = 0;
        size_t blank = 0;
        for (size_t i = 0; i < lay.words.len; i++)
        {
            letters += wv[i].nletters;
            blank += count_blank(wv[i].data, wv[i].nletters);
        }
        printf("word vectors: %zu letters, %zu blank\n", letters, blank);
        word_vectors_free(wv, lay.words.len);
    }
    view_map_add(&map, extra, img, work);
    if (orig != NULL && lay.cells.rows > 0 && lay.cells.cols > 0)
    {
        int rows = lay.cells.rows;
        int cols = lay.cells.cols;
        int n = rows < cols ? rows : cols;
        struct found_word demo[3];
        demo[0].x0 = 0;
        demo[0].y0 = 0;
        demo[0].x1 = cols - 1;
        demo[0].y1 = 0;
        demo[1].x0 = 0;
        demo[1].y0 = 0;
        demo[1].x1 = n - 1;
        demo[1].y1 = n - 1;
        demo[2].x0 = cols - 1;
        demo[2].y0 = 0;
        demo[2].x1 = cols - 1;
        demo[2].y1 = rows - 1;
        draw_solution(orig, &map, &lay, demo, 3);
        snprintf(buf, sizeof(buf), "%s/result.png", outdir);
        if (save_result(orig, buf) == 0)
        {
            printf("saved %s (demo: first row, diagonal, last column)\n",
                   buf);
        }
    }
    layout_free(&lay);
    SDL_FreeSurface(work);
    SDL_FreeSurface(orig);
    SDL_FreeSurface(img);
    return 0;
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s --selftest\n"
            "       %s image [-l] [-n] [-d] [-a angle] [-o outdir]\n"
            "  -l  local (Sauvola) binarization instead of Otsu\n"
            "  -n  no small-component cleaning\n"
            "  -d  no automatic deskew\n"
            "  -a  manual rotation in degrees (replaces automatic deskew)\n"
            "  -o  output directory (default: out)\n",
            prog, prog);
}

int main(int argc, char **argv)
{
    const char *image = NULL;
    const char *outdir = "out";
    int local = 0;
    int clean = 1;
    int deskew = 1;
    double angle = 0.0;
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--selftest") == 0)
        {
            return run_selftest();
        }
        else if (strcmp(argv[i], "-l") == 0)
        {
            local = 1;
        }
        else if (strcmp(argv[i], "-n") == 0)
        {
            clean = 0;
        }
        else if (strcmp(argv[i], "-d") == 0)
        {
            deskew = 0;
        }
        else if (strcmp(argv[i], "-a") == 0 && i + 1 < argc)
        {
            angle = atof(argv[++i]);
        }
        else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
        {
            outdir = argv[++i];
        }
        else if (argv[i][0] != '-')
        {
            image = argv[i];
        }
        else
        {
            usage(argv[0]);
            return 2;
        }
    }
    if (image == NULL)
    {
        usage(argv[0]);
        return 2;
    }
    return run_image(image, local, angle, deskew, clean, outdir);
}
