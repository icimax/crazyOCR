#include "gui.h"
#include "preprocess.h"

struct OcrGui {
    GtkWidget *window;
    GtkWidget *menu;
    GtkWidget *canvas;
    GtkWidget *status;
    GtkWidget *summary;
    GtkWidget *checks;
    GtkWidget *save;
    GtkWidget *rotation_row;
    GtkWidget *rotation_angle;
    GdkPixbuf *original;
    GdkPixbuf *image;
    GdkPixbuf *source;
    OcrRequest request;
    gpointer user_data;
    gboolean busy;
};

static const char css[] =
    "window, dialog { background: #032334; color: #88c4d5; }"
    "* { font-family: monospace; font-size: 15px; }"
    "label { color: #88c4d5; }"
    "button, menubar, menu, menuitem, entry {"
    " background: #032334; color: #88c4d5; box-shadow: none; }"
    "button { border: 1px solid transparent; padding: 6px; }"
    "button:hover, menuitem:hover { background: #164359; }"
    "button:focus { border: 1px solid #9acbd0; }"
    "button:disabled { color: #507280; }"
    "#title, #footer, menubar {"
    " border-bottom: 2px solid #9acbd0; padding: 10px; }"
    "#processing { border-left: 2px solid #9acbd0; padding: 28px; }"
    "#footer { border-top: 2px solid #9acbd0; border-bottom: 0; }";

static void load_background_css(OcrGui *gui) {
    // Load Background from assets folder
    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;

    gtk_css_provider_load_from_path(provider, "assets/background.css", &error);

    if (error) {
        g_warning("Cannot load background CSS: %s", error->message);
        g_clear_error(&error);
    } else {
        gtk_style_context_add_provider_for_screen(
            gtk_widget_get_screen(gui->window), GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 1);
    }

    g_object_unref(provider);
}
static GtkWidget *label(const char *text) {
    // Create a text label
    GtkWidget *widget = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(widget), 0.0f);
    return widget;
}

void ocr_gui_set_status(OcrGui *gui, const char *message) {
    // Update status ("OCR solved" or "Image loaded" etc...)
    char *text = g_strdup_printf("Status: %s", message);
    gtk_label_set_text(GTK_LABEL(gui->status), text);
    g_free(text);
}

void ocr_gui_set_progress(OcrGui *gui, guint columns, guint rows, guint words,
                          gboolean grid_found, gboolean words_found,
                          gboolean recognized) {
    // Update grid, row and word count + checks when each process done
    char *text =
        g_strdup_printf("Grid: %u x %u\nWords: %u", columns, rows, words);
    gtk_label_set_text(GTK_LABEL(gui->summary), text);
    g_free(text);

    text = g_strdup_printf("[%c] Grid detected\n[%c] Words detected\n"
                           "[%c] OCR completed",
                           grid_found ? 'x' : ' ', words_found ? 'x' : ' ',
                           recognized ? 'x' : ' ');

    gtk_label_set_text(GTK_LABEL(gui->checks), text);
    g_free(text);
}

void ocr_gui_set_busy(OcrGui *gui, gboolean busy) {
    // Ocr wants to do one thing at a time :3
    gui->busy = busy;
    gtk_widget_set_sensitive(gui->menu, !busy);
    gtk_widget_set_sensitive(gui->save, !busy);
    gtk_widget_set_sensitive(gui->rotation_row, !busy);
}

void ocr_gui_set_image(OcrGui *gui, GdkPixbuf *image) {
    // Display image
    g_return_if_fail(GDK_IS_PIXBUF(image));
    g_object_ref(image);
    g_clear_object(&gui->image);
    gui->image = image;
    g_clear_object(&gui->source);
    gui->source = g_object_ref(image);
    ocr_gui_set_progress(gui, 0, 0, 0, FALSE, FALSE, FALSE);
    gtk_widget_queue_draw(gui->canvas);
}

void ocr_gui_set_preview(OcrGui *gui, GdkPixbuf *image) {
    // Display a result without replacing the input image
    g_return_if_fail(GDK_IS_PIXBUF(image));
    g_object_ref(image);
    g_clear_object(&gui->image);
    gui->image = image;
    gtk_widget_queue_draw(gui->canvas);
}

static void error_dialog(OcrGui *gui, const char *message) {
    // error message display
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(gui->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_ERROR,
        GTK_BUTTONS_CLOSE, "%s", message);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static gboolean draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    // Display the loaded image
    OcrGui *gui = data;
    double width = gtk_widget_get_allocated_width(widget);
    double height = gtk_widget_get_allocated_height(widget);

    if (gui->image) {
        double iw = gdk_pixbuf_get_width(gui->image);
        double ih = gdk_pixbuf_get_height(gui->image);
        double scale = MIN((width - 32) / iw, (height - 32) / ih);
        if (scale <= 0)
            return FALSE;
        cairo_save(cr);
        cairo_translate(cr, (width - iw * scale) / 2,
                        (height - ih * scale) / 2);
        cairo_scale(cr, scale, scale);
        gdk_cairo_set_source_pixbuf(cr, gui->image, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
    } else {
        PangoLayout *layout = gtk_widget_create_pango_layout(
            widget, "IMAGE\n\nLoad a puzzle image");
        int tw, th;

        pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);
        pango_layout_get_pixel_size(layout, &tw, &th);
        cairo_set_source_rgb(cr, 224.0 / 255.0, 224.0 / 255.0, 224.0 / 255.0);
        cairo_move_to(cr, (width - tw) / 2, (height - th) / 2);
        pango_cairo_show_layout(cr, layout);
        g_object_unref(layout);
    }
    return FALSE;
}

static void load_image(GtkWidget *widget, gpointer data) {
    // Select and load image
    OcrGui *gui = data;
    GtkWidget *dialog;
    GtkFileFilter *filter = gtk_file_filter_new();
    (void)widget;

    dialog = gtk_file_chooser_dialog_new(
        "Load puzzle image", GTK_WINDOW(gui->window),
        GTK_FILE_CHOOSER_ACTION_OPEN, "Cancel", GTK_RESPONSE_CANCEL, "Open",
        GTK_RESPONSE_ACCEPT, NULL);

    gtk_file_filter_set_name(filter, "Supported images");
    gtk_file_filter_add_pixbuf_formats(filter);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        GError *error = NULL;
        GdkPixbuf *image = gdk_pixbuf_new_from_file(path, &error);

        if (image) {
            GdkPixbuf *oriented = gdk_pixbuf_apply_embedded_orientation(image);
            g_object_unref(image);
            g_clear_object(&gui->original);
            gui->original = oriented;
            ocr_gui_set_image(gui, oriented);
            ocr_gui_set_status(gui, "Image loaded");
        } else {
            error_dialog(gui, error->message);
            g_clear_error(&error);
        }
        g_free(path);
    }
    gtk_widget_destroy(dialog);
}

static void reset_image(GtkWidget *widget, gpointer data) {
    // Reset image if painted on
    OcrGui *gui = data;
    (void)widget;
    if (!gui->original)
        return;
    ocr_gui_set_image(gui, gui->original);
    ocr_gui_set_status(gui, "Original image restored");
}

static void save_image(GtkWidget *widget, gpointer data) {
    // Save image as PNG
    OcrGui *gui = data;
    GtkWidget *dialog;
    (void)widget;

    if (!gui->image) {
        ocr_gui_set_status(gui, "Load an image before saving");
        return;
    }

    dialog = gtk_file_chooser_dialog_new(
        "Save current image as PNG", GTK_WINDOW(gui->window),
        GTK_FILE_CHOOSER_ACTION_SAVE, "Cancel", GTK_RESPONSE_CANCEL, "Save",
        GTK_RESPONSE_ACCEPT, NULL);

    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog),
                                                   TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), "image.png");

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        GError *error = NULL;

        if (!gdk_pixbuf_save(gui->image, path, "png", &error, NULL)) {
            error_dialog(gui, error->message);
            g_clear_error(&error);
        } else
            ocr_gui_set_status(gui, "Current image saved as PNG");
        g_free(path);
    }
    gtk_widget_destroy(dialog);
}

static void request_action(GtkWidget *widget, gpointer data) {
    // Call specific action
    OcrGui *gui = data;
    if (gui->busy)
        return;
    OcrAction action =
        GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "action"));
    if (action >= OCR_PREPROCESS && !gui->source) {
        ocr_gui_set_status(gui, "Load an image first");
        return;
    }
    if (!gui->request) {
        ocr_gui_set_status(gui, "Backend not connected");
        return;
    }
    gui->request(gui, action, gui->source, gui->user_data);
}

// CONVERT FROM GTK PIXBUF TO SDL SURFACE
static SDL_Surface *pixbuf_to_surface(GdkPixbuf *image) {
    int width = gdk_pixbuf_get_width(image);
    int height = gdk_pixbuf_get_height(image);
    int channels = gdk_pixbuf_get_n_channels(image);
    int stride = gdk_pixbuf_get_rowstride(image);
    const guchar *pixels = gdk_pixbuf_read_pixels(image);

    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);

    if (!surface)
        return NULL;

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

            Uint32 color = SDL_MapRGB(surface->format, r, g, b);
            set_pixel(surface, x, y, color);
        }
    }

    return surface;
}

// CONVERT FROM SDL SURFACE TO GTK PIXBUF
static GdkPixbuf *surface_to_pixbuf(SDL_Surface *surface) {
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

static void rotation_requested(GtkWidget *widget, gpointer data) {
    // rotate image
    OcrGui *gui = data;
    (void)widget;

    if (gui->busy)
        return;

    if (!gui->image) {
        ocr_gui_set_status(gui, "Load an image first");
        return;
    }

    gtk_spin_button_update(GTK_SPIN_BUTTON(gui->rotation_angle));

    double degrees =
        gtk_spin_button_get_value(GTK_SPIN_BUTTON(gui->rotation_angle));

    if (degrees == 0.0 || degrees == 360.0 || degrees == -360.0) {
        ocr_gui_set_status(gui, "No rotation needed");
        return;
    }

    SDL_Surface *source = pixbuf_to_surface(gui->image);

    if (!source) {
        ocr_gui_set_status(gui, "Cannot allocate rotation input");
        return;
    }

    grayscale(source);
    SDL_Surface *rotated = rotate(source, degrees, 255);

    SDL_FreeSurface(source);

    if (!rotated) {
        ocr_gui_set_status(gui, "Image rotation failed");
        return;
    }

    GdkPixbuf *result = surface_to_pixbuf(rotated);
    SDL_FreeSurface(rotated);

    if (!result) {
        ocr_gui_set_status(gui, "Cannot allocate rotated preview");
        return;
    }

    ocr_gui_set_image(gui, result);
    g_object_unref(result);

    char *message = g_strdup_printf("Image rotated by %.1f degrees", degrees);
    ocr_gui_set_status(gui, message);
    g_free(message);
}
static void auto_rotation_requested(GtkWidget *widget, gpointer data) {
    // Dispatch automatic rotation to the backend worker
    OcrGui *gui = data;
    (void)widget;

    if (gui->busy)
        return;
    if (!gui->source) {
        ocr_gui_set_status(gui, "Load an image first");
        return;
    }
    if (!gui->request) {
        ocr_gui_set_status(gui, "Backend not connected");
        return;
    }

    gui->request(gui, OCR_AUTO_ROTATE, gui->source, gui->user_data);
}

static GtkWidget *button(GtkWidget *box, const char *text, GCallback callback,
                         OcrGui *gui) {
    // Create button
    GtkWidget *widget = gtk_button_new_with_label(text);
    gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 0);
    g_signal_connect(widget, "clicked", callback, gui);
    return widget;
}

static GtkWidget *row(GtkWidget *box) {
    // Create row
    GtkWidget *widget = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 0);
    return widget;
}

static GtkWidget *submenu(GtkWidget *bar, const char *name) {
    // Create dropdown menu
    GtkWidget *item = gtk_menu_item_new_with_label(name);
    GtkWidget *menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(bar), item);
    return menu;
}

static void menu_item(GtkWidget *menu, const char *text, GCallback callback,
                      OcrGui *gui, OcrAction action) {
    // Create dropdown entry
    GtkWidget *item = gtk_menu_item_new_with_label(text);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    g_object_set_data(G_OBJECT(item), "action", GINT_TO_POINTER(action));
    g_signal_connect(item, "activate", callback, gui);
}

static gboolean closing(GtkWidget *widget, GdkEvent *event, gpointer data) {
    // Allowed to close?
    OcrGui *gui = data;
    (void)widget;
    (void)event;
    if (gui->busy)
        ocr_gui_set_status(gui, "Wait for the current operation to finish");
    return gui->busy;
}

static gboolean key_pressed(GtkWidget *widget, GdkEventKey *event,
                            gpointer data) {
    // Key pressed event (handles ESCAPE rn)
    (void)data;
    if (event->keyval != GDK_KEY_Escape)
        return FALSE;
    gtk_window_close(GTK_WINDOW(widget));
    return TRUE;
}

static void destroy(GtkWidget *widget, gpointer data) {
    // Destroy window, free variables
    OcrGui *gui = data;
    (void)widget;
    g_clear_object(&gui->image);
    g_clear_object(&gui->original);
    g_clear_object(&gui->source);
    g_free(gui);
}

OcrGui *ocr_gui_new(GtkApplication *app, OcrRequest request,
                    gpointer user_data) {
    // Create a new interface
    OcrGui *gui = g_new0(OcrGui, 1);
    GtkWidget *root, *title, *line, *menu, *body, *panel, *footer;
    GtkCssProvider *provider = gtk_css_provider_new();

    gui->request = request;
    gui->user_data = user_data;
    gui->window = gtk_application_window_new(app);

    gtk_widget_set_name(gui->window, "ocr-window");
    gtk_window_set_title(GTK_WINDOW(gui->window), "OCR Word Search Solver");
    gtk_window_set_default_size(GTK_WINDOW(gui->window), 800, 700);

    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gtk_widget_get_screen(gui->window), GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
    load_background_css(gui);

    root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(root, "ocr-root");
    gtk_container_add(GTK_CONTAINER(gui->window), root);

    GtkWidget *banner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    gtk_widget_set_name(banner, "artwork-banner");
    gtk_box_pack_start(GTK_BOX(root), banner, FALSE, FALSE, 0);

    /*title = label("OCR Word Search Solver");
    gtk_widget_set_name(title, "title");

    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);
    */

    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *logo = gtk_label_new(NULL);

    gtk_label_set_markup(
        GTK_LABEL(logo),
        "<span foreground=\"#FFFF00\" "
        "font_family=\"monospace\" size=\"800\" weight=\"bold\">"
        "                       ##########                       \n"
        "                 ######################                 \n"
        "             ##############################             \n"
        "          ####################################          \n"
        "        ########################################        \n"
        "      ############################################      \n"
        "     ##############################################     \n"
        "    ################################################    \n"
        "   ###################*+;:  :;+*#####################   \n"
        "  #################*:            :*##################  \n"
        " ################*:                :*################# \n"
        " ################;                  ;################# \n"
        "################+                    +#################\n"
        "################:                    :#################\n"
        "################                      #################\n"
        "################                      #################\n"
        "################:                    :#################\n"
        "################+                    +#################\n"
        " ################;                  ;################# \n"
        " #################;                ;################## \n"
        "  ##################*;          ;*###################  \n"
        "   ####################*+;::;+*#####################   \n"
        "    ################################################    \n"
        "     ##############################################     \n"
        "      ****####################################****      \n"
        "        ******############################******        \n"
        "          ********####################********          \n"
        "             **********##########**********             \n"
        "                 **********************                 \n"
        "                       **********                       "
        "</span>");

    gtk_label_set_line_wrap(GTK_LABEL(logo), FALSE);
    gtk_label_set_justify(GTK_LABEL(logo), GTK_JUSTIFY_CENTER);
    gtk_widget_set_valign(logo, GTK_ALIGN_CENTER);

    title = label("OCR Word Search Solver");

    gtk_widget_set_name(title, "application-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_widget_set_valign(title, GTK_ALIGN_CENTER);

    gtk_widget_set_name(header, "title");
    gtk_box_pack_start(GTK_BOX(header), logo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), title, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(banner), header, FALSE, FALSE, 0);

    gui->menu = gtk_menu_bar_new();
    gtk_widget_set_name(gui->menu, "artwork-menu");
    gtk_box_pack_start(GTK_BOX(banner), gui->menu, FALSE, FALSE, 0);
    menu = submenu(gui->menu, "File");

    menu_item(menu, "Load image", G_CALLBACK(load_image), gui, 0);
    menu_item(menu, "Reset", G_CALLBACK(reset_image), gui, 0);
    menu_item(menu, "Save image", G_CALLBACK(save_image), gui, 0);
    menu = submenu(gui->menu, "Train");
    menu_item(menu, "Train network", G_CALLBACK(request_action), gui,
              OCR_TRAIN);
    menu = submenu(gui->menu, "Solve");
    menu_item(menu, "Preprocess", G_CALLBACK(request_action), gui,
              OCR_PREPROCESS);
    menu_item(menu, "Run OCR", G_CALLBACK(request_action), gui, OCR_RECOGNIZE);
    menu_item(menu, "Run solver", G_CALLBACK(request_action), gui, OCR_SOLVE);

    body = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_name(body, "ocr-body");

    gtk_box_pack_start(GTK_BOX(root), body, TRUE, TRUE, 0);
    gui->canvas = gtk_drawing_area_new();

    gtk_widget_set_name(gui->canvas, "ocr-canvas");

    gtk_widget_set_size_request(gui->canvas, 280, 260);
    gtk_paned_pack1(GTK_PANED(body), gui->canvas, TRUE, FALSE);
    gtk_paned_set_position(GTK_PANED(body), 425);
    panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 24);
    gtk_widget_set_name(panel, "processing");
    gtk_paned_pack2(GTK_PANED(body), panel, FALSE, FALSE);
    gtk_box_pack_start(GTK_BOX(panel), label("Processing"), FALSE, FALSE, 0);

    gui->summary = label("Grid: - x -\nWords: -");
    gtk_box_pack_start(GTK_BOX(panel), gui->summary, FALSE, FALSE, 0);

    gui->checks = label("[ ] Grid detected\n[ ] Words detected\n"
                        "[ ] OCR completed");

    gtk_box_pack_start(GTK_BOX(panel), gui->checks, FALSE, FALSE, 0);
    gui->rotation_row = row(panel);
    gtk_box_pack_start(GTK_BOX(gui->rotation_row), label("Angle (deg):"), FALSE,
                       FALSE, 0);
    gui->rotation_angle = gtk_spin_button_new_with_range(-360, 360, 0.5);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(gui->rotation_angle), 1);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(gui->rotation_angle), TRUE);
    gtk_spin_button_set_update_policy(GTK_SPIN_BUTTON(gui->rotation_angle),
                                      GTK_UPDATE_IF_VALID);
    gtk_entry_set_width_chars(GTK_ENTRY(gui->rotation_angle), 6);
    gtk_box_pack_start(GTK_BOX(gui->rotation_row), gui->rotation_angle, FALSE,
                       FALSE, 0);
    button(gui->rotation_row, "Rotate", G_CALLBACK(rotation_requested), gui);
    button(gui->rotation_row, "Auto rotate",
           G_CALLBACK(auto_rotation_requested), gui);
    footer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_name(footer, "footer");
    gtk_box_pack_start(GTK_BOX(root), footer, FALSE, FALSE, 0);
    gui->status = label("Status: Ready - load an image");

    gtk_label_set_line_wrap(GTK_LABEL(gui->status), TRUE);
    gtk_box_pack_start(GTK_BOX(footer), gui->status, FALSE, FALSE, 0);
    line = row(footer);
    gui->save = button(line, "Save", G_CALLBACK(save_image), gui);

    g_signal_connect(gui->canvas, "draw", G_CALLBACK(draw), gui);
    g_signal_connect(gui->window, "delete-event", G_CALLBACK(closing), gui);
    g_signal_connect(gui->window, "key-press-event", G_CALLBACK(key_pressed),
                     gui);
    g_signal_connect(gui->window, "destroy", G_CALLBACK(destroy), gui);

    return gui;
}

void ocr_gui_present(OcrGui *gui) {
    // Display interface created by ocr_gui_new()
    gtk_widget_show_all(gui->window);
    gtk_window_present(GTK_WINDOW(gui->window));
}
