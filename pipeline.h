#ifndef OCR_PIPELINE_H
#define OCR_PIPELINE_H

#include "decoupage.h"
#include "display.h"
#include <gdk-pixbuf/gdk-pixbuf.h>

typedef struct {
    SDL_Surface *binary;
    SDL_Surface *grid;
    SDL_Surface *word_list;
    struct grid_cells cells;
    struct box_list words;
    gboolean grid_found;
    gboolean words_found;
    SDL_Surface *original;
    struct view_map map;
    struct layout layout;
} OcrPipeline;

gboolean ocr_pipeline_build(GdkPixbuf *image, OcrPipeline *out, GError **error);
GdkPixbuf *ocr_pipeline_preview(const OcrPipeline *pipeline);
gboolean ocr_pipeline_save_letters(const OcrPipeline *pipeline,
                                   char **directory, GError **error);
void ocr_pipeline_clear(OcrPipeline *pipeline);
GdkPixbuf *ocr_pipeline_draw_solution(OcrPipeline *pipeline,
                                      const struct found_word *found,
                                      size_t count);
GdkPixbuf *ocr_pipeline_rotate(GdkPixbuf *image, double *correction,
                               GError **error);
#endif
