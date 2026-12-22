#ifndef OCR_RECOGNIZE_H
#define OCR_RECOGNIZE_H

#include "backend.h"

gboolean ocr_recognize(const OcrPipeline *pipeline, char ***rows, char ***words,
                       gpointer data, GError **error);

void ocr_reload_network(void);

#endif