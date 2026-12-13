#include "backend.h"
#include "neuralnetwork/neural.h"
#include "recognize.h"
#include "solver.h"
#include <glib/gstdio.h>
#include <string.h>
#include <unistd.h>

#define TRAIN_EPOCHS 20
#define TRAIN_WEIGHTS "neuralnetwork/weight.txt"
#define TRAIN_DATASET "neuralnetwork/data/tool/dataset"

typedef struct {
    OcrGui *gui;
    OcrBackend *backend;
    OcrAction action;
    GdkPixbuf *input;
    GdkPixbuf *preview;
    OcrPipeline pipeline;
    gboolean recognized;
    char *message;
    char *dataset;
} Job;

static void job_free(gpointer data) {
    Job *job = data;
    g_clear_object(&job->input);
    g_clear_object(&job->preview);
    ocr_pipeline_clear(&job->pipeline);
    g_free(job->message);
    g_free(job->dataset);
    g_free(job);
}

static gboolean letters(const char *text, gsize length) {
    if (!text || strlen(text) != length || length == 0 || length > 298)
        return FALSE;
    for (gsize i = 0; i < length; i++) {
        if (!g_ascii_isalpha(text[i]))
            return FALSE;
    }
    return TRUE;
}

static gboolean valid_text(Job *job, char **rows, char **words) {
    OcrPipeline *p = &job->pipeline;
    if (!rows || !words || p->cells.rows < 1 || p->cells.rows > 1000 ||
        p->cells.cols < 1 || p->cells.cols > 298 ||
        g_strv_length(rows) != (guint)p->cells.rows ||
        g_strv_length(words) != p->words.len)
        return FALSE;
    for (int i = 0; i < p->cells.rows; i++) {
        if (!letters(rows[i], p->cells.cols))
            return FALSE;
    }
    for (guint i = 0; words[i]; i++) {
        if (!letters(words[i], strlen(words[i])))
            return FALSE;
    }
    return words[0] != NULL;
}

static gboolean solve_words(Job *job, char **rows, char **words,
                            GError **error) {
    char *path = NULL;
    int fd = g_file_open_tmp("ocr-grid-XXXXXX", &path, error);

    if (fd < 0)
        return FALSE;
    close(fd);

    char *text = g_strjoinv("\n", rows);
    gboolean ok = g_file_set_contents(path, text, -1, error);
    g_free(text);

    if (ok) {
        guint count = g_strv_length(words);
        guint hits = 0;
        struct found_word *found = g_new0(struct found_word, count);
        for (guint i = 0; i < count; i++) {
            g_print("%s: ", words[i]);
            solver(path, words[i]);
            found[i].x0 = -1;
            if (solver_result(&found[i].x0, &found[i].y0, &found[i].x1,
                              &found[i].y1)) {
                hits++;
            }
        }
        GdkPixbuf *solved =
            ocr_pipeline_draw_solution(&job->pipeline, found, count);
        if (solved) {
            g_clear_object(&job->preview);
            job->preview = solved;
        }
        g_free(found);
        job->message = g_strdup_printf("Solver finished: %u of %u words found.",
                                       hits, count);
    }

    g_unlink(path);
    g_free(path);

    if (ok) {
        job->message =
            g_strdup("Solver finished. See terminal for coordinates.");
    }
    return ok;
}

static void worker(GTask *task, gpointer source, gpointer data,
                   GCancellable *cancel) {
    Job *job = data;
    GError *error = NULL;
    char **rows = NULL;
    char **words = NULL;
    (void)source;
    (void)cancel;
    if (job->action == OCR_TRAIN) {
        float accuracy = 0.0f;
        int count =
            train_network(job->dataset, TRAIN_WEIGHTS, TRAIN_EPOCHS, &accuracy);
        if (count > 0) {
            ocr_reload_network();
            job->message =
                g_strdup_printf("Training done: %d images, %.1f%% accuracy. "
                                "Weights saved.",
                                count, accuracy);
        } else {
            job->message = g_strdup_printf(
                "No image a_0001.bmp, b_0001.bmp... in %s", job->dataset);
        }
        goto done;
    }
    if (job->action == OCR_AUTO_ROTATE) {
        double correction = 0.0;
        job->preview = ocr_pipeline_rotate(job->input, &correction, &error);
        if (job->preview) {
            job->message = g_strdup_printf("Grid axes aligned by %.2f degrees.",
                                           correction);
        }
        goto done;
    }
    gboolean ok = ocr_pipeline_build(job->input, &job->pipeline, &error);
    job->preview = ocr_pipeline_preview(&job->pipeline);
    if (!ok)
        goto done;
    if (job->action == OCR_PREPROCESS) {
        char *directory = NULL;
        if (ocr_pipeline_save_letters(&job->pipeline, &directory, &error)) {
            job->message = g_strdup_printf(
                "Letter images saved in %s (28 x 28 BMP).", directory);
        }
        g_free(directory);
        goto done;
    }
    if (!job->backend->recognize) {
        job->message = g_strdup(
            "Preprocessing completed. Character recognition is not "
            "connected; the solver needs recognized letters and words.");
        goto done;
    }
    ok = job->backend->recognize(&job->pipeline, &rows, &words,
                                 job->backend->recognize_data, &error);
    if (!ok)
        goto done;
    if (!valid_text(job, rows, words)) {
        g_set_error_literal(&error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA,
                            "Recognition returned invalid grid or words.");
        goto done;
    }
    job->recognized = TRUE;
    if (job->action == OCR_SOLVE)
        solve_words(job, rows, words, &error);
    else
        job->message = g_strdup("Character recognition completed.");
done:
    if (error) {
        g_free(job->message);
        job->message = g_strdup(error->message);
        g_clear_error(&error);
    }
    if (!job->message)
        job->message = g_strdup("Processing failed without an error message.");
    g_strfreev(rows);
    g_strfreev(words);
    g_task_return_boolean(task, TRUE);
}

static void finished(GObject *source, GAsyncResult *result, gpointer data) {
    Job *job = g_task_get_task_data(G_TASK(result));
    (void)source;
    (void)data;
    g_task_propagate_boolean(G_TASK(result), NULL);
    if (job->preview && job->action == OCR_AUTO_ROTATE)
        ocr_gui_set_image(job->gui, job->preview);
    else if (job->preview)
        ocr_gui_set_preview(job->gui, job->preview);
    if (job->action != OCR_TRAIN &&
        (job->action != OCR_AUTO_ROTATE || job->preview)) {
        ocr_gui_set_progress(
            job->gui, job->pipeline.cells.cols, job->pipeline.cells.rows,
            (guint)job->pipeline.words.len, job->pipeline.grid_found,
            job->pipeline.words_found, job->recognized);
    }
    ocr_gui_set_status(job->gui, job->message);
    ocr_gui_set_busy(job->gui, FALSE);
    g_application_release(G_APPLICATION(job->backend->app));
}

char *choose_dataset(GtkApplication *app) {
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Choose the dataset folder", gtk_application_get_active_window(app),
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, "_Cancel", GTK_RESPONSE_CANCEL,
        "_Train", GTK_RESPONSE_ACCEPT, NULL);

    char *start = g_canonicalize_filename(TRAIN_DATASET, NULL);
    if (g_file_test(start, G_FILE_TEST_IS_DIR))
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), start);
    g_free(start);
    char *folder = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        folder = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    return folder;
}

void start_training(OcrGui *gui, gpointer data) {
    OcrBackend *backend = data;
    char *folder = choose_dataset(backend->app);
    if (!folder) {
        ocr_gui_set_status(gui, "Training cancelled.");
        return;
    }
    Job *job = g_new0(Job, 1);
    job->gui = gui;
    job->backend = backend;
    job->action = OCR_TRAIN;
    job->dataset = folder;
    ocr_gui_set_busy(gui, TRUE);
    ocr_gui_set_status(gui, "Training... (progress bar in the terminal)");
    g_application_hold(G_APPLICATION(backend->app));
    GTask *task = g_task_new(NULL, NULL, finished, NULL);
    g_task_set_task_data(task, job, job_free);
    g_task_run_in_thread(task, worker);
    g_object_unref(task);
}

void ocr_backend_request(OcrGui *gui, OcrAction action, GdkPixbuf *image,
                         gpointer data) {
    if (action == OCR_TRAIN) {
        start_training(gui, data);
        return;
    }
    if (action != OCR_PREPROCESS && action != OCR_RECOGNIZE &&
        action != OCR_SOLVE && action != OCR_AUTO_ROTATE) {
        ocr_gui_set_status(gui, "This action is not connected yet.");
        return;
    }
    if (!image) {
        ocr_gui_set_status(gui, "Load an image first.");
        return;
    }
    Job *job = g_new0(Job, 1);
    job->gui = gui;
    job->backend = data;
    job->action = action;
    job->input = gdk_pixbuf_copy(image);
    if (!job->input) {
        job_free(job);
        ocr_gui_set_status(gui, "Cannot allocate a working image.");
        return;
    }
    ocr_gui_set_busy(gui, TRUE);
    ocr_gui_set_status(gui, "Processing image...");
    g_application_hold(G_APPLICATION(job->backend->app));
    GTask *task = g_task_new(NULL, NULL, finished, NULL);
    g_task_set_task_data(task, job, job_free);
    g_task_run_in_thread(task, worker);
    g_object_unref(task);
}
