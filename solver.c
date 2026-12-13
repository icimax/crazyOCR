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
static int hit[4];
static int has_hit = 0;

static void print_found(int row0, int col0, int row1, int col1) {
    hit[0] = col0;
    hit[1] = row0;
    hit[2] = col1;
    hit[3] = row1;
    has_hit = 1;
    printf("(%d,%d)(%d,%d)\n", col0, row0, col1, row1);
}
int solver_result(int *x0, int *y0, int *x1, int *y1) {
    if (!has_hit) {
        return 0;
    }
    *x0 = hit[0];
    *y0 = hit[1];
    *x1 = hit[2];
    *y1 = hit[3];
    has_hit = 0;
    return 1;
}
int right(char **table, char *word, int size, int x, int y, int acce) {
    int len = y;
    int p = 0;
    int check = 0;
    while (p < size && len < (int)strlen(table[x]) && check <= acce) {
        if (table[x][len] != *(word + p)) {
            check++;
        }
        p++;
        len++;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int left(char **table, char *word, int size, int x, int y, int acce) {
    int len = y;
    int p = 0;
    int check = 0;
    while (p < size && len >= 0 && len < (int)strlen(table[x]) &&
           check <= acce) {
        if (table[x][len] != *(word + p)) {
            check++;
        }
        p++;
        len--;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int up(char **table, char *word, int size, int x, int y, int acce) {
    int len = x;
    int p = 0;
    int check = 0;
    while (p < size && len >= 0 && y < (int)strlen(table[len]) &&
           check <= acce) {
        if (table[len][y] != *(word + p)) {
            check++;
        }
        p++;
        len--;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int down(char **table, char *word, int size, int x, int y, int acce) {
    int nb_l = 0;
    while (table[nb_l] != NULL) {
        nb_l++;
    }
    int len = x;
    int p = 0;
    int check = 0;
    while (p < size && len < nb_l && y < (int)strlen(table[len]) &&
           check <= acce) {
        if (table[len][y] != *(word + p)) {
            check++;
        }
        p++;
        len++;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int up_right(char **table, char *word, int size, int x, int y, int acce) {
    int len = x;
    int leno = y;
    int p = 0;
    int check = 0;
    while (p < size && len >= 0 && leno >= 0 &&
           leno < (int)strlen(table[len]) && check <= acce) {
        if (table[len][leno] != *(word + p)) {
            check++;
        }
        p++;
        len--;
        leno++;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int up_left(char **table, char *word, int size, int x, int y, int acce) {
    int len = x;
    int leno = y;
    int p = 0;
    int check = 0;
    while (p < size && len >= 0 && leno >= 0 &&
           leno < (int)strlen(table[len]) && check <= acce) {
        if (table[len][leno] != *(word + p)) {
            check++;
        }
        p++;
        len--;
        leno--;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int down_right(char **table, char *word, int size, int x, int y, int acce) {
    int len = x;
    int leno = y;
    int p = 0;
    int nb_l = 0;
    int check = 0;
    while (table[nb_l] != NULL) {
        nb_l++;
    }
    while (p < size && len < nb_l && leno < (int)strlen(table[len]) &&
           check <= acce) {
        if (table[len][leno] != *(word + p)) {
            check++;
        }
        p++;
        len++;
        leno++;
    }
    if (p == size && check <= acce) {
        return 1;
    }
    return 0;
}

int down_left(char **table, char *word, int size, int x, int y, int acce) {
    int len = x;
    int leno = y;
    int p = 0;
    int nb_l = 0;
    int check = 0;
    while (table[nb_l] != NULL) {
        nb_l++;
    }
    while (p < size && len < nb_l && leno >= 0 &&
           leno < (int)strlen(table[len]) && check <= acce) {
        if (table[len][leno] != *(word + p)) {
            check++;
        }
        p++;
        len++;
        leno--;
    }
    if (p == size && check <= acce) {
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

void miniscule(char *x) {
    int i = 0;
    while (x[i] != '\0') {
        if (x[i] >= 'A' && x[i] <= 'Z') {
            x[i] = x[i] + ('a' - 'A');
        }
        i++;
    }
}

void solver(char *file, char *w) {
    char word[999];
    strncpy(word, w, 998);
    word[998] = '\0';
    miniscule(word);
    int size = 0;
    while (*(word + size) != '\0') {
        size++;
    }
    if (size == 0) {
        printf("Not Found\n");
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
        line[strcspn(line, "\r\n")] = '\0';
        miniscule(line);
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
    int acce = 0;
    while (acce <= 1) {
        x = 0;
        while (x < max_x) {
            y = 0;
            while (y < max_y) {
                if (right(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x, y + size - 1);
                    free_table(table, parcour);
                    return;
                }
                if (left(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x, y - size + 1);
                    free_table(table, parcour);
                    return;
                }
                if (down(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x + size - 1, y);
                    free_table(table, parcour);
                    return;
                }
                if (up(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x - size + 1, y);
                    free_table(table, parcour);
                    return;
                }
                if (down_right(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x + size - 1, y + size - 1);
                    free_table(table, parcour);
                    return;
                }
                if (down_left(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x + size - 1, y - size + 1);
                    free_table(table, parcour);
                    return;
                }
                if (up_right(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x - size + 1, y + size - 1);
                    free_table(table, parcour);
                    return;
                }
                if (up_left(table, word, size, x, y, acce) == 1) {
                    print_found(x, y, x - size + 1, y - size + 1);
                    free_table(table, parcour);
                    return;
                }
                y++;
            }
            x++;
        }
        acce++;
    }
    printf("Not Found\n");
    free_table(table, parcour);
    return;
}

/*
int main(void)
{
        solver("grille.txt", "CHAT");
        solver("grille.txt", "ROSE");
        solver("grille.txt", "PAIN");
        solver("grille.txt", "META");
        return 0;
}
*/

/*
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        printf("Usage: %s fichier mot\n", argv[0]);
        return 1;
    }

    solver(argv[1], argv[2]);

    return 0;
}
*/