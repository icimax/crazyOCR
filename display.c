#include "display.h"
#include "preprocess.h"
#include <SDL_image.h>
#include <math.h>
#include <string.h>

#define DISPLAY_PI 3.14159265358979323846

void view_map_init(struct view_map *m)
{
    if (m != NULL)
    {
        m->n = 0;
    }
}

int view_map_add(struct view_map *m, double angle,
                 const SDL_Surface *before, const SDL_Surface *after)
{
    if (m == NULL || before == NULL || after == NULL)
    {
        return -1;
    }
    if (angle == 0.0)
    {
        return 0;
    }
    if (m->n >= 2)
    {
        return -1;
    }
    struct rot_step *s = m->step + m->n;
    s->angle = angle;
    s->sw = before->w;
    s->sh = before->h;
    s->dw = after->w;
    s->dh = after->h;
    m->n++;
    return 0;
}

void view_map_apply(const struct view_map *m, double x, double y,
                    double *ox, double *oy)
{
    for (int k = m->n - 1; k >= 0; k--)
    {
        const struct rot_step *s = m->step + k;
        double rad = DISPLAY_PI * s->angle / 180.0;
        double c = cos(rad);
        double sn = sin(rad);
        double dx = x - (s->dw - 1) / 2.0;
        double dy = y - (s->dh - 1) / 2.0;
        double sx = c * dx + sn * dy + (s->sw - 1) / 2.0;
        double sy = -sn * dx + c * dy + (s->sh - 1) / 2.0;
        x = sx;
        y = sy;
    }
    *ox = x;
    *oy = y;
}

void blend_pixel(SDL_Surface *s, int x, int y, const Uint8 *col,
                        double a)
{
    if (x < 0 || y < 0 || x >= s->w || y >= s->h || a <= 0.0)
    {
        return;
    }
    Uint8 r;
    Uint8 g;
    Uint8 b;
    SDL_GetRGB(get_pixel(s, x, y), s->format, &r, &g, &b);
    r = (Uint8)(r * (1.0 - a) + col[0] * a + 0.5);
    g = (Uint8)(g * (1.0 - a) + col[1] * a + 0.5);
    b = (Uint8)(b * (1.0 - a) + col[2] * a + 0.5);
    set_pixel(s, x, y, SDL_MapRGB(s->format, r, g, b));
}

double seg_dist(double px, double py, double ax, double ay,
                       double bx, double by)
{
    double vx = bx - ax;
    double vy = by - ay;
    double len2 = vx * vx + vy * vy;
    double t = 0.0;
    if (len2 > 0.0)
    {
        t = ((px - ax) * vx + (py - ay) * vy) / len2;
    }
    t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    double dx = px - (ax + t * vx);
    double dy = py - (ay + t * vy);
    return sqrt(dx * dx + dy * dy);
}

void draw_capsule(SDL_Surface *s, double x0, double y0, double x1,
                  double y1, double radius, double thick,
                  Uint8 r, Uint8 g, Uint8 b)
{
    Uint8 col[3] = {r, g, b};
    double pad = radius + thick + 2.0;
    int xa = (int)floor(fmin(x0, x1) - pad);
    int xb = (int)ceil(fmax(x0, x1) + pad);
    int ya = (int)floor(fmin(y0, y1) - pad);
    int yb = (int)ceil(fmax(y0, y1) + pad);
    xa = xa < 0 ? 0 : xa;
    ya = ya < 0 ? 0 : ya;
    xb = xb > s->w - 1 ? s->w - 1 : xb;
    yb = yb > s->h - 1 ? s->h - 1 : yb;
    for (int y = ya; y <= yb; y++)
    {
        for (int x = xa; x <= xb; x++)
        {
            double d = seg_dist(x, y, x0, y0, x1, y1);
            double ring = thick / 2.0 + 0.5 - fabs(d - radius);
            ring = ring < 0.0 ? 0.0 : (ring > 1.0 ? 1.0 : ring);
            double fill = d <= radius ? 0.15 : 0.0;
            blend_pixel(s, x, y, col, ring > fill ? ring : fill);
        }
    }
}

int draw_solution(SDL_Surface *dst, const struct view_map *map,
                  const struct layout *lay, const struct found_word *words,
                  size_t n)
{
    static const Uint8 palette[8][3] = {
        {230, 40, 40}, {30, 110, 230}, {20, 160, 60}, {240, 140, 0},
        {150, 50, 200}, {0, 170, 190}, {220, 40, 150}, {120, 120, 0}
    };
    if (dst == NULL || map == NULL || lay == NULL || lay->cells.cells == NULL
        || (words == NULL && n > 0) || dst->format->BytesPerPixel != 4)
    {
        return -1;
    }
    int rows = lay->cells.rows;
    int cols = lay->cells.cols;
    for (size_t i = 0; i < n; i++)
    {
        const struct found_word *w = words + i;
        if (w->x0 < 0 || w->y0 < 0 || w->x1 < 0 || w->y1 < 0
            || w->x0 >= cols || w->x1 >= cols
            || w->y0 >= rows || w->y1 >= rows)
        {
            continue;
        }
        const struct box *a = lay->cells.cells + w->y0 * cols + w->x0;
        const struct box *b = lay->cells.cells + w->y1 * cols + w->x1;
        double ax;
        double ay;
        double bx;
        double by;
        view_map_apply(map, a->x + (a->w - 1) / 2.0,
                       a->y + (a->h - 1) / 2.0, &ax, &ay);
        view_map_apply(map, b->x + (b->w - 1) / 2.0,
                       b->y + (b->h - 1) / 2.0, &bx, &by);
        double side = a->w < a->h ? a->w : a->h;
        double thick = 0.10 * side < 2.0 ? 2.0 : 0.10 * side;
        const Uint8 *c = palette[i % 8];
        draw_capsule(dst, ax, ay, bx, by, 0.42 * side, thick,
                     c[0], c[1], c[2]);
    }
    return 0;
}

int ends_with(const char *s, const char *suffix)
{
    size_t n = strlen(s);
    size_t m = strlen(suffix);
    return n >= m && strcmp(s + n - m, suffix) == 0;
}

int save_result(SDL_Surface *s, const char *path)
{
    if (s == NULL || path == NULL)
    {
        return -1;
    }
    if (ends_with(path, ".png") || ends_with(path, ".PNG"))
    {
        return IMG_SavePNG(s, path);
    }
    return SDL_SaveBMP(s, path);
}
