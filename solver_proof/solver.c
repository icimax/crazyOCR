#include "solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
goal (write function that takes one file name (fichier texte) and a word the
function will give theposition of the first and last letter if its not found
return not found if founf return(x0,y0)(x1,y1))
*/

/*
grille = [
    ["C", "H", "A", "T", "#"],
    ["A", "#", "U", "#", "M"],
    ["R", "O", "S", "E", "#"],
    ["#", "#", "T", "#", "P"],
    ["P", "A", "I", "N", "#"],
]
*/
// mot_dedans(chat, aussi, car, patin,rose,meta,)

int right(char **table, char *word, int size, int x, int y) {
    int len = y;
    int p = 0;

    while (len < (int)strlen(table[x]) && p < size &&
           table[x][len] == *(word + p)) {
        p++;
        len++;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int left(char **table, char *word, int size, int x, int y) {
    int len = y;
    int p = 0;
    while (p < size && len >= 0 && table[x][len] == *(word + p)) {
        p++;
        len--;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int up(char **table, char *word, int size, int x, int y) {
    int len = x;
    int p = 0;
    while (p < size && len >= 0 && y < (int)strlen(table[len]) &&
           table[len][y] == *(word + p)) {
        p++;
        len--;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int down(char **table, char *word, int size, int x, int y) {
    int nb_l = 0;
    while (table[nb_l] != NULL) {
        nb_l++;
    }
    int len = x;
    int p = 0;
    while (p < size && len < nb_l && y < (int)strlen(table[len]) &&
           table[len][y] == *(word + p)) {
        p++;
        len++;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int up_right(char **table, char *word, int size, int x, int y) {
    int len = x;
    int leno = y;
    int p = 0;
    while (p < size && len >= 0 && leno >= 0 &&
           leno < (int)strlen(table[len]) && table[len][leno] == *(word + p)) {
        p++;
        len--;
        leno++;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int up_left(char **table, char *word, int size, int x, int y) {
    int len = x;
    int leno = y;
    int p = 0;
    while (p < size && len >= 0 && leno >= 0 &&
           leno < (int)strlen(table[len]) && table[len][leno] == *(word + p)) {
        p++;
        len--;
        leno--;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int down_right(char **table, char *word, int size, int x, int y) {
    int len = x;
    int leno = y;
    int p = 0;
    int nb_l = 0;
    while (table[nb_l] != NULL) {
        nb_l++;
    }
    while (p < size && len < nb_l && leno < (int)strlen(table[len]) &&
           table[len][leno] != '\0' && table[len][leno] == *(word + p)) {
        p++;
        len++;
        leno++;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

int down_left(char **table, char *word, int size, int x, int y) {
    int len = x;
    int leno = y;
    int p = 0;
    int nb_l = 0;
    while (table[nb_l] != NULL) {
        nb_l++;
    }
    while (p < size && len < nb_l && leno >= 0 &&
           leno < (int)strlen(table[len]) && table[len][leno] == *(word + p)) {
        p++;
        len++;
        leno--;
    }
    if (p == size) {
        return 1;
    }
    return 0;
}

void free_table(char **table, int parcour) {
    for (int i = 0; i < parcour; i++) {
        free(table[i]);
    }
    free(table);
}

void solver(char *file, char *word) {
    int size = 0;
    while (*(word + size) != '\0') {
        size++;
    }
    if (size == 0) {
        printf("Not Found");
        return;
    }
    FILE *f = fopen(file, "r");
    if (f == NULL) {
        printf("Not Found\n");
        return;
    }
    char **table = NULL;
    char line[300];
    int parcour = 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        char **temporary = realloc(table, (parcour + 1) * sizeof(char *));
        if (temporary == NULL) {
            fclose(f);
            free_table(table, parcour);
            printf("Not Found\n");
            return;
        }
        table = temporary;
        table[parcour] = malloc(strlen(line) + 1);
        if (table[parcour] == NULL) {
            fclose(f);
            free_table(table, parcour);
            printf("Not Found\n");
            return;
        }
        strcpy(table[parcour], line);
        parcour++;
    }
    char **temporary = realloc(table, (parcour + 1) * sizeof(char *));
    if (temporary == NULL) {
        fclose(f);
        free_table(table, parcour);
        printf("Not Found\n");
        return;
    }
    table = temporary;
    table[parcour] = NULL;
    fclose(f);
    if (parcour == 0) {
        printf("Not Found\n");
        free(table);
        return;
    }
    int x = 0;
    int y = 0;
    int max_x = 0;
    int max_y = 0;
    while (table[max_x] != NULL) {
        max_x++;
    }
    while (table[0][max_y] != '\0') {
        max_y++;
    }
    while (x < max_x) {
        y = 0;
        while (y < max_y) {
            if (right(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x, y + size - 1);
                free_table(table, parcour);
                return;
            }
            if (left(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x, y - size + 1);
                free_table(table, parcour);
                return;
            }
            if (down(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x + size - 1, y);
                free_table(table, parcour);
                return;
            }
            if (up(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x - size + 1, y);
                free_table(table, parcour);
                return;
            }
            if (down_right(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x + size - 1,
                       y + size - 1);
                free_table(table, parcour);
                return;
            }
            if (down_left(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x + size - 1,
                       y - size + 1);
                free_table(table, parcour);
                return;
            }
            if (up_right(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x - size + 1,
                       y + size - 1);
                free_table(table, parcour);
                return;
            }
            if (up_left(table, word, size, x, y) == 1) {
                printf("Found: (%d, %d) to (%d, %d)\n", x, y, x - size + 1,
                       y - size + 1);
                free_table(table, parcour);
                return;
            }
            y++;
        }
        x++;
    }
    printf("Not Found\n");
    free_table(table, parcour);
    return;
}

/*
int main(void)
{
        solver("grid.txt", "CHAT");
        solver("grid.txt", "ROSE");
        solver("grid.txt", "PAIN");
        solver("grid.txt", "META");
        return 0;
}
*/

int main(int argc, char **argv) {
    if (argc != 3) {
        printf("Usage: %s <file> <word>\n", argv[0]);
        return 1;
    }

    solver(argv[1], argv[2]);

    return 0;
}
