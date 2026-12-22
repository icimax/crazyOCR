#include "recognize.h"
#include "neuralnetwork/neural.h"
#include <locale.h>
#include <stdlib.h>

#define NET_INPUT (28 * 28)

static struct network *cached_net = NULL;

struct network *get_network(void) {
    static struct network *net = NULL;
    static const char *paths[] = {"neuralnetwork/weight.txt", "weight.txt"};
    for (size_t i = 0; cached_net == NULL && i < G_N_ELEMENTS(paths); i++)
        cached_net = load_weights(paths[i], NET_INPUT);
    return cached_net;
}

void ocr_reload_network(void) {
    cached_net = NULL;
}

char read_letter(const char *dir, const char *name) {
    char *path = g_build_filename(dir, name, NULL);
    char letter = 'X';
    if (g_file_test(path, G_FILE_TEST_EXISTS)) {
        char c = inference_path(path);
        if (c >= 'A' && c <= 'Z')
            letter = c;
    }
    g_free(path);
    return letter;
}

gboolean ocr_recognize(const OcrPipeline *pipeline, char ***rows, char ***words,
                       gpointer data, GError **error) {
    (void)data;
    struct network *net = get_network();
    if (!net) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED,
                            "Cannot load the network weights "
                            "(neuralnetwork/weight.txt).");
        return FALSE;
    }
    char *dir = NULL;
    if (!ocr_pipeline_save_letters(pipeline, &dir, error)) {
        g_free(dir);
        return FALSE;
    }
    int nrows = pipeline->cells.rows;
    int ncols = pipeline->cells.cols;
    char **grid = g_new0(char *, nrows + 1);
    for (int r = 0; r < nrows; r++) {
        grid[r] = g_new0(char, ncols + 1);
        for (int c = 0; c < ncols; c++) {
            char *name = g_strdup_printf("grid_r%02d_c%02d.bmp", r, c);
            grid[r][c] = read_letter(dir, name);
            g_free(name);
        }
    }
    size_t n = pipeline->words.len;
    char **list = g_new0(char *, n + 1);
    for (size_t i = 0; i < n; i++) {
        size_t len = pipeline->layout.letters[i].len;
        list[i] = g_new0(char, len + 1);
        for (size_t j = 0; j < len; j++) {
            char *name = g_strdup_printf("word_%02d_l%02d.bmp", (int)i, (int)j);
            list[i][j] = read_letter(dir, name);
            g_free(name);
        }
    }
    g_free(dir);
    *rows = grid;
    *words = list;
    return TRUE;
}