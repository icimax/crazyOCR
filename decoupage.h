#ifndef DECOUPAGE_H
#define DECOUPAGE_H
 
#include <SDL2/SDL.h>
struct box
{
    int x;
    int y;
    int w;
    int h;
};
struct box_list
{
    struct box *items;
    size_t len;
};
 
struct grid_cells
{
    int rows;
    int cols;
    struct box *cells;
};

int *label_components(SDL_Surface *surface, int *count);
struct box_list component_boxes(int *labels,int w,int h, int count,struct box_list out);
int find_grid(SDL_Surface *surface, struct box *out, int* labels, int count);
int find_word_list(SDL_Surface *surface, const struct box *grid,struct box *out, int*labels, int count);
int median(int *tab, int n);
int count_bands(const int *proj, int len);
int find_cells(SDL_Surface *grid_surface, struct grid_cells *out);
SDL_Surface *crop(SDL_Surface *surface, const struct box *b);
int find_bands(const int *proj, int len, int **starts, int **ends);
int split_bands(SDL_Surface *s, int by_rows, struct box_list *out);
int split_words(SDL_Surface *list_surface, struct box_list *out);
int split_letters(SDL_Surface *word_surface, struct box_list *out);
SDL_Surface *extract_letter(SDL_Surface *surface, const struct box *b,int size);
SDL_Surface *resize(SDL_Surface *surface, int new_w, int new_h);
int save_letter(SDL_Surface *s, const struct box *b, int size,const char *path);
int save_letters(const char *dir, SDL_Surface *grid_surface,
                 const struct grid_cells *cells,
                 SDL_Surface *list_surface,
                 const struct box_list *words, int size);

void box_list_free(struct box_list *l);
void grid_cells_free(struct grid_cells *g);

#endif
