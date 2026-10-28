#ifndef DECOUPAGE_H
#define DECOUPAGE_H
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

#endif