#include "neuralnetwork/neural.h"
#include <stdio.h>
#include <stdlib.h>

/* take a picture and use neural network function with that image
 *
 *the function of maxime
 *
 */
// output
// word_(nummot en int)_(int pour quelle letrre cest dans le mot)
//%s/grid_r%02d_c%02d.bmp
//%s/word_%02d_l%02d%s
// THE_FUNCTION cest la fonction qui obtient le truc

int give(int rows, int cols, const size_t *word_lens, size_t n_words) {
    char path[999];
    FILE *fgrille = fopen("grille.txt", "w");
    if (fgrille == NULL) {
        return -1;
    }
    int r = 0;
    while (r < rows) {
        int c = 0;
        while (c < cols) {
            snprintf(path, sizeof(path), "output/grid_r%02d_c%02d.bmp", r, c);
            fputc(inference(path), fgrille);
            c++;
        }
        fputc('\n', fgrille);
        r++;
    }
    fclose(fgrille);
    FILE *fwords = fopen("mots.txt", "w");
    if (fwords == NULL) {
        return -1;
    }
    size_t i = 0;
    while (i < n_words) {
        size_t j = 0;
        while (j < word_lens[i]) {
            snprintf(path, sizeof(path), "output/word_%02d_l%02d.bmp", (int)i,
                     (int)j);
            fputc(inference(path), fwords);
            j++;
        }
        fputc('\n', fwords);
        i++;
    }
    fclose(fwords);
    return 0;
}