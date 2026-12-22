#ifndef OCR_BACKEND_H
#define OCR_BACKEND_H

#include "gui.h"
#include "pipeline.h"

typedef gboolean (*OcrRecognize)(const OcrPipeline *pipeline, char ***rows,
                                 char ***words, gpointer data, GError **error);

typedef struct {
    GtkApplication *app;
    OcrRecognize recognize;
    gpointer recognize_data;
} OcrBackend;

void ocr_backend_request(OcrGui *gui, OcrAction action, GdkPixbuf *image,
                         gpointer data);

#endif
