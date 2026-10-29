#include "gui.h"

static void activate(GtkApplication *app, gpointer user_data)
{
    GtkWindow *window = gtk_application_get_active_window(app);
    (void)user_data;
    if (window)
        gtk_window_present(window);
    else
        ocr_gui_present(ocr_gui_new(app, NULL, NULL));
}

int main(int argc, char **argv)
{
    GtkApplication *app;
    int result;

    app = gtk_application_new("org.epita.ocrgui", (GApplicationFlags)0);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    result = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return result;
}
