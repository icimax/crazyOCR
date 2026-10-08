#include <gtk/gtk.h>

static void on_work_clicked(GtkButton *button, gpointer data){
	GtkLabel *label = GTK_LABEL(data);
	(void)button;
	gtk_label_set_text(label, "THIS WORKS HOORAYYY");
}

static void on_reset_clicked(GtkButton *button, gpointer data){
	GtkLabel *label = GTK_LABEL(data);
	(void)button;
	gtk_label_set_text(label, "GTK test interface");
}

static void activate(GtkApplication *app, gpointer data){
	GtkWidget *window;
	GtkWidget *box;
	GtkWidget *label;
	GtkWidget *work_button;
	GtkWidget *reset_button;

	(void)data;

	window = gtk_application_window_new(app);
	gtk_window_set_title(GTK_WINDOW(window), "GTK Test");
	gtk_window_set_default_size(GTK_WINDOW(window), 500, 300);
	box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
	gtk_container_set_border_width(GTK_CONTAINER(box), 20);
	label = gtk_label_new("GTK test interface");
	work_button = gtk_button_new_with_label("Work pls");
	reset_button = gtk_button_new_with_label("Reset");
	g_signal_connect(
			work_button,
			"clicked",
			G_CALLBACK(on_work_clicked),
			label
			);
	g_signal_connect(
			reset_button,
			"clicked",
			G_CALLBACK(on_reset_clicked),
			label
			);
	gtk_box_pack_start(
			GTK_BOX(box),
			label,
			FALSE,
			FALSE,
			0
			);
	gtk_box_pack_start(
			GTK_BOX(box),
			work_button,
			FALSE,
			FALSE,
			0
			);
	gtk_box_pack_start(
			GTK_BOX(box),
			reset_button,
			FALSE,
			FALSE,
			0
			);
	gtk_container_add(GTK_CONTAINER(window), box);
	gtk_widget_show_all(window);
}

int main(int argc, char **argv){
	GtkApplication *app;
	int status;
	app = gtk_application_new(
			"com.epita.ocrsolver",
			G_APPLICATION_DEFAULT_FLAGS
			);

	g_signal_connect(
			app,
			"activate",
			G_CALLBACK(activate),
			NULL
			);

	status = g_application_run(
			G_APPLICATION(app),
			argc,
			argv
			);

	g_object_unref(app);

	return status;
}
