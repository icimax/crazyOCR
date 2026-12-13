#ifndef OCR_GUI_H
#define OCR_GUI_H

#include <gtk/gtk.h>

typedef struct OcrGui OcrGui;

typedef enum {
    OCR_TRAIN,
    OCR_LOAD_MODEL,
    OCR_SAVE_MODEL,
    OCR_PREPROCESS,
    OCR_RECOGNIZE,
    OCR_SOLVE,
    OCR_AUTO_ROTATE
} OcrAction;

typedef void (*OcrRequest)(OcrGui *gui, OcrAction action, GdkPixbuf *image,
                           gpointer user_data);

OcrGui *ocr_gui_new(GtkApplication *app, OcrRequest request,
                    gpointer user_data);

void ocr_gui_present(OcrGui *gui);

void ocr_gui_set_busy(OcrGui *gui, gboolean busy);

void ocr_gui_set_status(OcrGui *gui, const char *message);

void ocr_gui_set_progress(OcrGui *gui, guint columns, guint rows, guint words,
                          gboolean grid_found, gboolean words_found,
                          gboolean recognized);
void ocr_gui_set_preview(OcrGui *gui, GdkPixbuf *image);
void ocr_gui_set_image(OcrGui *gui, GdkPixbuf *image);

#endif
