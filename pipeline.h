#ifndef OCR_PIPELINE_H
#define OCR_PIPELINE_H

#include <gdk-pixbuf/gdk-pixbuf.h>
#include "decoupage.h"

typedef struct {
	SDL_Surface *binary;
	SDL_Surface *grid;
	SDL_Surface *word_list;
	struct grid_cells cells;
	struct box_list words;
	gboolean grid_found;
	gboolean words_found;
} OcrPipeline;

GdkPixbuf *ocr_pipeline_rotate(GdkPixbuf *image, double *correction,
        GError **error);
gboolean ocr_pipeline_build(GdkPixbuf *image, OcrPipeline *out,
		GError **error);
GdkPixbuf *ocr_pipeline_preview(const OcrPipeline *pipeline);
gboolean ocr_pipeline_save_letters(const OcrPipeline *pipeline,
		char **directory, GError **error);
void ocr_pipeline_clear(OcrPipeline *pipeline);

#endif
