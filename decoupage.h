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

int *label_components(const struct image *img, int *count);
int component_boxes(const int *labels, int w, int h, int count,struct box_list *out);
int find_grid(const struct image *img, struct box *out);
int find_word_list(const struct image *img, const struct box *grid,struct box *out);
int find_cells(const struct image *grid_img, struct grid_cells *out);
int split_words(const struct image *list_img, struct box_list *out);
int split_letters(const struct image *word_img, struct box_list *out);
struct image *extract_letter(const struct image *img,const struct box *b, int size);
struct image *resize(const struct image *img, int new_w, int new_h);
int save_letters(const char *dir, const struct image *grid_img,
                const struct grid_cells *cells,
                const struct image *list_img,
                const struct box_list *words, int size);

void box_list_free(struct box_list *l);
void grid_cells_free(struct grid_cells *g);

#endif