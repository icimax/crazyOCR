#ifndef DISPLAY_H
#define DISPLAY_H

#include "decoupage.h"
#include <stddef.h>

struct rot_step
{
    double angle;
    int sw;
    int sh;
    int dw;
    int dh;
};
struct view_map
{
    struct rot_step step[2];
    int n;
};

struct found_word
{
    int x0;
    int y0;
    int x1;
    int y1;
};

void view_map_init(struct view_map *m);
int view_map_add(struct view_map *m, double angle,
                 const SDL_Surface *before, const SDL_Surface *after);

void view_map_apply(const struct view_map *m, double x, double y,
                    double *ox, double *oy);

void draw_capsule(SDL_Surface *s, double x0, double y0, double x1,
                  double y1, double radius, double thick,
                  Uint8 r, Uint8 g, Uint8 b);

int draw_solution(SDL_Surface *dst, const struct view_map *map,
                  const struct layout *lay, const struct found_word *words,
                  size_t n);
                  
int save_result(SDL_Surface *s, const char *path);
#endif
