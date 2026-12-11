#include "backend.h"
#include "recognize.h"
static void activate(GtkApplication *app, gpointer user_data){
    GtkWindow *window = gtk_application_get_active_window(app);

    if (window){
        gtk_window_present(window);
    }
    else{
        OcrGui *gui = ocr_gui_new(
            app, ocr_backend_request, user_data);

        ocr_gui_present(gui);
    }
}

int main(int argc, char **argv){
    gtk_disable_setlocale();
    if (SDL_Init(0) != 0){
        g_printerr("SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    GtkApplication *app = gtk_application_new(
        "org.epita.ocrgui", (GApplicationFlags)0);

    OcrBackend backend = {app, ocr_recognize, NULL};

    g_signal_connect(
        app, "activate", G_CALLBACK(activate), &backend);

    int result = g_application_run(
        G_APPLICATION(app), argc, argv);

    g_object_unref(app);
    SDL_Quit();

    return result;
}
