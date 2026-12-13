#ifndef DECOUPAGE_H
#define DECOUPAGE_H

#include <SDL2/SDL.h>
enum layout_status {
    LAYOUT_OK = 0,
    LAYOUT_ERR_ARG = -1,
    LAYOUT_ERR_MEM = -2,
    LAYOUT_ERR_GRID = -3,
    LAYOUT_ERR_CELLS = -4,
    LAYOUT_ERR_WORDS = -5
};

struct box {
    int x;
    int y;
    int w;
    int h;
};
struct box_list {
    struct box *items;
    size_t len;
};

struct grid_cells {
    int rows;
    int cols;
    struct box *cells;
};
struct word_vectors {
    size_t nletters;
    float *data;
};
struct layout {
    struct box grid;
    struct grid_cells cells;
    struct box list;
    struct box_list words;
    struct box_list *letters;
};

struct box_list component_boxes(int *labels, int w, int h, int count,
                                struct box_list out);
int find_grid(SDL_Surface *surface, struct box *out, int *labels, int count);
int find_word_list(SDL_Surface *surface, const struct box *grid,
                   struct box *out, int *labels, int count);
int median(int *tab, int n);
int count_bands(const int *proj, int len);
int find_cells(SDL_Surface *grid_surface, struct grid_cells *out);
SDL_Surface *crop(SDL_Surface *surface, const struct box *b);
int find_bands(const int *proj, int len, int **starts, int **ends);
float *letter_to_vector(SDL_Surface *letter);
float *grid_vectors(SDL_Surface *grid, const struct grid_cells *c, int size);
int word_vectors_build(SDL_Surface *list, const struct box_list *words,
                       int size, struct word_vectors **out);
void word_vectors_free(struct word_vectors *w, size_t n);
int split_bands(SDL_Surface *s, int by_rows, struct box_list *out);
int split_words(SDL_Surface *list_surface, struct box_list *out);
int split_letters(SDL_Surface *word_surface, struct box_list *out);
SDL_Surface *extract_letter(SDL_Surface *surface, const struct box *b,
                            int size);
SDL_Surface *extract_cell_letter(SDL_Surface *surface, const struct box *b,
                                 int size);
SDL_Surface *resize(SDL_Surface *surface, int new_w, int new_h);
int save_letter(SDL_Surface *s, const struct box *b, int size, int cell_mode,
                const char *path);
int analyze_layout(SDL_Surface *bin, struct layout *out);
void layout_free(struct layout *l);
int layout_is_sane(SDL_Surface *bin, const struct layout *l);
int analyze_layout_retry(SDL_Surface *bin, int local, struct layout *out,
                         SDL_Surface **work, double *angle);
int save_letters(const char *dir, SDL_Surface *grid_surface,
                 const struct grid_cells *cells, SDL_Surface *list_surface,
                 const struct box_list *words, int size);

void box_list_free(struct box_list *l);
void grid_cells_free(struct grid_cells *g);

int draw_layout_debug(SDL_Surface *src, const struct layout *l,
                      const char *path);
#endif
