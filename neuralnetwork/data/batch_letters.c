/* Batch tool: run the real pipeline on many images and save the letters
 * of each one in <outdir>/<image name>/.  Usage:
 *   ./batch_letters OUTDIR image1.png image2.png ...
 */
#include "pipeline.h"
#include <SDL.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <stdio.h>

#define LETTER_SIZE 28

static char *stem_of(const char *path) {
    char *base = g_path_get_basename(path);
    char *dot = strrchr(base, '.');
    if (dot)
        *dot = '\0';
    return base;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s OUTDIR image...\n", argv[0]);
        return 1;
    }
    if (SDL_Init(0) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    if (g_mkdir_with_parents(argv[1], 0755) != 0) {
        fprintf(stderr, "cannot create %s\n", argv[1]);
        return 1;
    }
    int ok = 0;
    int bad = 0;
    for (int i = 2; i < argc; i++) {
        GError *error = NULL;
        GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file(argv[i], &error);
        if (!pixbuf) {
            fprintf(stderr, "%s: %s\n", argv[i], error->message);
            g_clear_error(&error);
            bad++;
            continue;
        }
        OcrPipeline pipeline = {0};
        if (!ocr_pipeline_build(pixbuf, &pipeline, &error)) {
            fprintf(stderr, "%s: %s\n", argv[i], error->message);
            g_clear_error(&error);
            ocr_pipeline_clear(&pipeline);
            g_object_unref(pixbuf);
            bad++;
            continue;
        }
        char *stem = stem_of(argv[i]);
        char *dir = g_build_filename(argv[1], stem, NULL);
        if (save_letters(dir, pipeline.grid, &pipeline.cells,
                         pipeline.word_list, &pipeline.words,
                         LETTER_SIZE) < 0) {
            fprintf(stderr, "%s: cannot save letters\n", argv[i]);
            bad++;
        } else {
            ok++;
        }
        g_free(dir);
        g_free(stem);
        ocr_pipeline_clear(&pipeline);
        g_object_unref(pixbuf);
        if ((ok + bad) % 25 == 0)
            printf("%d/%d done\n", ok + bad, argc - 2);
    }
    printf("%d ok, %d failed\n", ok, bad);
    SDL_Quit();
    return bad > 0 ? 2 : 0;
}