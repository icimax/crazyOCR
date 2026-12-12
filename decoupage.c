#include "decoupage.h"
#include "preprocess.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <math.h>
#include <string.h>

int find_bands(const int *proj, int len, int **starts, int **ends);
int find_lattice(const struct box_list *bl, int H, int w, int h,
                 struct box *out, struct box_list *members);

struct box_list component_boxes(int *labels,int w,int h, int count,struct box_list out)  // count is the number of number different 
{
	if (labels==NULL || w<1 || h<1 ||count<0)
	{
		out.items=NULL;
		out.len=0;
		return out;
	}
	if (count == 0)
	{
    		out.items = NULL;
    		out.len = 0;
    		return out;
	}
	out.items =malloc(sizeof(struct box)*(size_t)count);
	if (out.items==NULL)
	{
		out.len=0;
		return out;
	}
	out.len=(size_t)count;
	int i=0;
	while(i<count)
	{
		out.items[i].x=w;
		out.items[i].y=h;
		out.items[i].w=-1;
		out.items[i].h=-1;
		i++;
	}
	int parcour=0;
	while(parcour<(w*h))
	{
		int cur=labels[parcour];
		if(cur>0 && cur<count+1)
		{
			int x=parcour%w;
			int y=parcour/w;
			
			if (x < out.items[cur-1].x)
			{
                		out.items[cur-1].x=x;
			}
            		if (y < out.items[cur-1].y)
			{
               	 		out.items[cur-1].y=y;
			}
            		if (x > out.items[cur-1].w)
			{
                		out.items[cur-1].w=x;
			}
            		if (y > out.items[cur-1].h)
			{
                		out.items[cur-1].h=y;
			}
		}
		parcour++;

		
	}
	int go=0;
	while (go<count)
    	{
        if (out.items[go].w==-1) //check if nothing change, we never know
        {
            out.items[go].x = 0;
            out.items[go].y = 0;
            out.items[go].w = 0;
            out.items[go].h = 0;
        }
        else
        {
            out.items[go].w = out.items[go].w - out.items[go].x + 1;
            out.items[go].h = out.items[go].h - out.items[go].y + 1;
        }
        go++;
    	}
    	return out;
}

int box_in_region(const struct box *b, const struct box *r)
{
    int cx = b->x + b->w / 2;
    int cy = b->y + b->h / 2;
    return cx >= r->x && cx < r->x + r->w
        && cy >= r->y && cy < r->y + r->h;
}

int letter_height(const struct box_list *bl, const struct box *region,
                         int inside, int min_h, int max_h)
{
    if (min_h < 1 || max_h < min_h)
    {
        return 0;
    }
    int *hist = calloc((size_t)max_h + 3, sizeof(int));
    if (hist == NULL)
    {
        return 0;
    }
    for (size_t i = 0; i < bl->len; i++)
    {
        const struct box *b = bl->items + i;
        if (b->h < min_h || b->h > max_h)
        {
            continue;
        }
        if (region != NULL && box_in_region(b, region) != inside)
        {
            continue;
        }
        hist[b->h]++;
    }
    int best = 0;
    int best_score = 0;
    for (int h = min_h; h <= max_h; h++)
    {
        int score = hist[h - 1] + hist[h] + hist[h + 1];
        if (score > 0 && score >= best_score)
        {
            best = h;
            best_score = score;
        }
    }
    free(hist);
    return best;
}

int is_letter_like(const struct box *b, int H)
{
    return b->h * 10 >= H * 6 && b->h * 10 <= H * 15
        && b->w * 10 >= H && b->w * 10 <= H * 16;
}

int min_letter_h(const SDL_Surface *s)
{
    int m = (s->w < s->h ? s->w : s->h) / 150;
    return m < 3 ? 3 : m;
}


int get_boxes(int *labels, int w, int h, int count,
                     struct box_list *bl)
{
    bl->items = NULL;
    bl->len = 0;
    *bl = component_boxes(labels, w, h, count, *bl);
    if (bl->items == NULL)
    {  
        return -1;
    }
    return 0;
}
struct lat_ctx
{
    const struct box_list *bl;
    size_t *idx;
    size_t n;
    double *cx;
    double *cy;
    double *nn;
    size_t *par;
    size_t *cnt;
    size_t *mem;
};

size_t uf_find(size_t *p, size_t i)
{
    while (p[i] != i)
    {
        p[i] = p[p[i]];
        i = p[i];
    }
    return i;
}

int cluster_is_lattice(const struct box_list *bl, const size_t *mem,
                              size_t m, struct box *bounds)
{
    const struct box *f = bl->items + mem[0];
    int x0 = f->x;
    int y0 = f->y;
    int x1 = f->x + f->w;
    int y1 = f->y + f->h;
    for (size_t k = 1; k < m; k++)
    {
        const struct box *b = bl->items + mem[k];
        x0 = b->x < x0 ? b->x : x0;
        y0 = b->y < y0 ? b->y : y0;
        x1 = b->x + b->w > x1 ? b->x + b->w : x1;
        y1 = b->y + b->h > y1 ? b->y + b->h : y1;
    }
    int bw = x1 - x0;
    int bh = y1 - y0;
    int *rp = calloc((size_t)bh, sizeof(int));
    int *cp = calloc((size_t)bw, sizeof(int));
    if (rp == NULL || cp == NULL)
    {
        free(rp);
        free(cp);
        return -1;
    }
    for (size_t k = 0; k < m; k++)
    {
        const struct box *b = bl->items + mem[k];
        for (int y = b->y - y0; y < b->y - y0 + b->h; y++)
        {
            rp[y]++;
        }
        for (int x = b->x - x0; x < b->x - x0 + b->w; x++)
        {
            cp[x]++;
        }
    }
    int *rs;
    int *re;
    int *cs;
    int *ce;
    int rows = find_bands(rp, bh, &rs, &re);
    int cols = find_bands(cp, bw, &cs, &ce);
    free(rp);
    free(cp);
    int ok = 0;
    if (rows >= 5 && cols >= 5 && rs && re && cs && ce
        && m * 100 >= (size_t)rows * (size_t)cols * 80)
    {
        double py = ((rs[rows - 1] + re[rows - 1]) - (rs[0] + re[0]))
            / (2.0 * (rows - 1));
        double px = ((cs[cols - 1] + ce[cols - 1]) - (cs[0] + ce[0]))
            / (2.0 * (cols - 1));
        ok = py > 0 && px > 0 && px * 100 >= py * 65
            && px * 100 <= py * 155;
    }
    int err = rows < 0 || cols < 0;
    free(rs);
    free(re);
    free(cs);
    free(ce);
    if (err)
    {
        return -1;
    }
    bounds->x = x0;
    bounds->y = y0;
    bounds->w = bw;
    bounds->h = bh;
    return ok;
}
int lattice_search(struct lat_ctx *c, int H, int w, int h,
                          struct box *out, struct box_list *members)
{
    size_t n = c->n;
    for (size_t i = 0; i < n; i++)
    {
        const struct box *b = c->bl->items + c->idx[i];
        c->par[i] = i;
        c->cx[i] = b->x + b->w / 2.0;
        c->cy[i] = b->y + b->h / 2.0;
    }
    for (size_t i = 0; i < n; i++)
    {
        double best = -1;
        for (size_t j = 0; j < n; j++)
        {
            double dx = c->cx[i] - c->cx[j];
            double dy = c->cy[i] - c->cy[j];
            double d = dx * dx + dy * dy;
            if (j != i && (best < 0 || d < best))
            {
                best = d;
            }
        }
        c->nn[i] = sqrt(best);
    }
    for (size_t i = 0; i < n; i++)
    {
        for (size_t j = i + 1; j < n; j++)
        {
            double dx = c->cx[i] - c->cx[j];
            double dy = c->cy[i] - c->cy[j];
            double m = c->nn[i] > c->nn[j] ? c->nn[i] : c->nn[j];
            if (dx * dx + dy * dy <= 1.3 * 1.3 * m * m)
            {
                c->par[uf_find(c->par, i)] = uf_find(c->par, j);
            }
        }
    }
    for (size_t i = 0; i < n; i++)
    {
        c->cnt[uf_find(c->par, i)]++;
    }
    size_t best_root = n;
    size_t best_cnt = 0;
    struct box best_box = {0};
    for (size_t r = 0; r < n; r++)
    {
        if (c->cnt[r] < 25 || c->cnt[r] <= best_cnt)
        {
            continue;
        }
        size_t m = 0;
        for (size_t i = 0; i < n; i++)
        {
            if (uf_find(c->par, i) == r)
            {
                c->mem[m++] = c->idx[i];
            }
        }
        struct box bounds;
        int ok = cluster_is_lattice(c->bl, c->mem, m, &bounds);
        if (ok < 0)
        {
            return -1;
        }
        if (ok)
        {
            best_root = r;
            best_cnt = m;
            best_box = bounds;
        }
    }
    if (best_root == n)
    {
        return -1;
    }
    int margin = H / 4;
    int x0 = best_box.x - margin < 0 ? 0 : best_box.x - margin;
    int y0 = best_box.y - margin < 0 ? 0 : best_box.y - margin;
    int x1 = best_box.x + best_box.w + margin;
    int y1 = best_box.y + best_box.h + margin;
    x1 = x1 > w ? w : x1;
    y1 = y1 > h ? h : y1;
    if (members != NULL)
    {
        members->items = malloc(best_cnt * sizeof(struct box));
        if (members->items == NULL)
        {
            return -1;
        }
        members->len = 0;
        for (size_t i = 0; i < n; i++)
        {
            if (uf_find(c->par, i) == best_root)
            {
                members->items[members->len++] = c->bl->items[c->idx[i]];
            }
        }
    }
    out->x = x0;
    out->y = y0;
    out->w = x1 - x0;
    out->h = y1 - y0;
    return 0;
}
int find_lattice_raw(const struct box_list *bl, int H, int w, int h,
                        struct box *out, struct box_list *members)
{
    size_t *idx = malloc((bl->len + 1) * sizeof(size_t));
    size_t n = 0;
    if (idx == NULL)
    {
        return -1;
    }
    for (size_t i = 0; i < bl->len; i++)
    {
        if (is_letter_like(bl->items + i, H))
        {
            idx[n++] = i;
        }
    }
    if (n < 25 || n > 6000)
    {
        free(idx);
        return -1;
    }
    double *pos = malloc(3 * n * sizeof(double));
    size_t *big = calloc(3 * n, sizeof(size_t));
    int status = -1;
    if (pos != NULL && big != NULL)
    {
        struct lat_ctx c;
        c.bl = bl;
        c.idx = idx;
        c.n = n;
        c.cx = pos;
        c.cy = pos + n;
        c.nn = pos + 2 * n;
        c.par = big;
        c.cnt = big + n;
        c.mem = big + 2 * n;
        status = lattice_search(&c, H, w, h, out, members);
    }
    free(pos);
    free(big);
    free(idx);
    return status;
}
int find_grid(SDL_Surface *surface, struct box *out, int* labels, int count)
{
    if (!surface || !out || !labels || count <= 0)
    {
        return -1;
    }
    struct box_list bl;
    if (get_boxes(labels, surface->w, surface->h, count, &bl) != 0)
    {
        return -1;
    }
    long *area = calloc((size_t)count + 1, sizeof(long));
    if (area == NULL)
    {
        box_list_free(&bl);
        return -1;
    }
    size_t total = (size_t)surface->w * (size_t)surface->h;
    for (size_t i = 0; i < total; i++)
    {
        area[labels[i]]++;
    }
    int minh = min_letter_h(surface);
    int min_side = 5 * minh;
    size_t best = bl.len;
    int best_n = 0;
    int best_H = 0;
    size_t fb = 0;
    long fb_area = -1;
    for (size_t i = 0; i < bl.len; i++)
    {
        const struct box *c = bl.items + i;
        long box_area = (long)c->w * c->h;
        if (box_area > fb_area)
        {
            fb_area = box_area;
            fb = i;
        }
        if (c->w < min_side || c->h < min_side)
        {
            continue;
        }
        if (area[i + 1] * 10 > box_area * 4)
        {
            continue;
        }
        if (c->w * 10 < c->h * 4 || c->w * 10 > c->h * 25)
        {
            continue;
        }
        int H = letter_height(&bl, c, 1, minh, c->h);
        if (H == 0)
        {
            continue;
        }
        int n_in = 0;
        for (size_t j = 0; j < bl.len; j++)
        {
            if (j != i && box_in_region(bl.items + j, c)
                && is_letter_like(bl.items + j, H))
            {
                n_in++;
            }
        }
        if (n_in >= 25 && n_in > best_n)
        {
            best_n = n_in;
            best_H = H;
            best = i;
        }
    }
    if (best == bl.len)
    {
        struct box lat;
        int H0 = letter_height(&bl, NULL, 1, minh, surface->h);
        if (H0 > 0 && find_lattice(&bl, H0, surface->w, surface->h,
                                   &lat, NULL) == 0)
        {
            *out = lat;
        }
        else
        {
            *out = bl.items[fb];
        }
        
        free(area);
        box_list_free(&bl);
        return 0;
    }
    const struct box *g = bl.items + best;
    struct box lat2;
    struct box_list mem = { NULL, 0 };
    if (find_lattice(&bl, best_H, surface->w, surface->h, &lat2, &mem) == 0)
    {
        int cleaner = mem.len >= 25 && (int)mem.len < best_n;
        box_list_free(&mem);
        if (cleaner)
        {
            *out = lat2;
            free(area);
            box_list_free(&bl);
            return 0;
        }
    }
    int x0 = surface->w;
    int y0 = surface->h;
    int x1 = -1;
    int y1 = -1;
    for (size_t j = 0; j < bl.len; j++)
    {
        const struct box *b = bl.items + j;
        if (j == best || !box_in_region(b, g) || !is_letter_like(b, best_H))
        {
            continue;
        }
        if (b->x < x0)
        {
            x0 = b->x;
        }
        if (b->y < y0)
        {
            y0 = b->y;
        }
        if (b->x + b->w - 1 > x1)
        {
            x1 = b->x + b->w - 1;
        }
        if (b->y + b->h - 1 > y1)
        {
            y1 = b->y + b->h - 1;
        }
    }
    int margin = best_H / 4;
    x0 = x0 - margin < 0 ? 0 : x0 - margin;
    y0 = y0 - margin < 0 ? 0 : y0 - margin;
    x1 = x1 + margin > surface->w - 1 ? surface->w - 1 : x1 + margin;
    y1 = y1 + margin > surface->h - 1 ? surface->h - 1 : y1 + margin;
    out->x = x0;
    out->y = y0;
    out->w = x1 - x0 + 1;
    out->h = y1 - y0 + 1;
    free(area);
    box_list_free(&bl);
    return 0;
}

struct key_idx
{
    double v;
    size_t i;
};
int cmp_key(const void *a, const void *b)
{
    double d = ((const struct key_idx *)a)->v
             - ((const struct key_idx *)b)->v;
    return (d > 0) - (d < 0);
}
int cmp_size(const void *a, const void *b)
{
    size_t x = *(const size_t *)a;
    size_t y = *(const size_t *)b;
    return (x > y) - (x < y);
}
static int trim_axis(struct box_list *m, int H, int axis)
{
    while (m->len >= 4)
    {
        size_t n = m->len;
        struct key_idx *k = malloc(n * sizeof *k);
        size_t *cnt = malloc(n * sizeof *cnt);
        size_t *srt = malloc(n * sizeof *srt);
        char *drop = calloc(n, 1);
        if (k == NULL || cnt == NULL || srt == NULL || drop == NULL)
        {
            free(k); free(cnt); free(srt); free(drop);
            return -1;
        }
        for (size_t i = 0; i < n; i++)
        {
            const struct box *b = m->items + i;
            k[i].v = axis ? b->y + b->h / 2.0 : b->x + b->w / 2.0;
            k[i].i = i;
        }
        qsort(k, n, sizeof *k, cmp_key);
        size_t g = 0;
        for (size_t i = 0; i < n; i++)
        {
            if (i > 0 && k[i].v - k[i - 1].v <= H / 3.0)
            {
                cnt[g - 1]++;
            }
            else
            {
                cnt[g++] = 1;
            }
        }
        memcpy(srt, cnt, g * sizeof *srt);
        qsort(srt, g, sizeof *srt, cmp_size);
        size_t med = srt[g / 2];
        size_t f0 = 0, f1 = cnt[0];
        size_t l0 = n - cnt[g - 1], l1 = n;
        int first_bad = cnt[0] * 10 < 6 * med
                        || k[f1 - 1].v - k[f0].v > H;
        int last_bad = cnt[g - 1] * 10 < 6 * med
                       || k[l1 - 1].v - k[l0].v > H;
        size_t a = 0, z = 0;
        if (g >= 5 && first_bad)
        {
            a = f0; z = f1;
        }
        else if (g >= 5 && last_bad)
        {
            a = l0; z = l1;
        }
        if (z == a)
        {
            free(k); free(cnt); free(srt); free(drop);
            break;
        }
        for (size_t i = a; i < z; i++)
        {
            drop[k[i].i] = 1;
        }
        size_t out = 0;
        for (size_t i = 0; i < n; i++)
        {
            if (!drop[i])
            {
                m->items[out++] = m->items[i];
            }
        }
        m->len = out;
        free(k); free(cnt); free(srt); free(drop);
    }
    return 0;
}

int find_lattice(const struct box_list *bl, int H, int w, int h,
                 struct box *out, struct box_list *members)
{
    struct box_list own = { NULL, 0 };
    struct box_list *m = members != NULL ? members : &own;
    if (find_lattice_raw(bl, H, w, h, out, m) != 0)
    {
        return -1;
    }
    size_t before = m->len;
    if (trim_axis(m, H, 1) != 0 || trim_axis(m, H, 0) != 0)
    {
        box_list_free(m);
        return -1;
    }
    if (m->len != before && m->len > 0)
    {
        int x0 = m->items[0].x, y0 = m->items[0].y;
        int x1 = x0 + m->items[0].w, y1 = y0 + m->items[0].h;
        for (size_t i = 1; i < m->len; i++)
        {
            const struct box *b = m->items + i;
            x0 = b->x < x0 ? b->x : x0;
            y0 = b->y < y0 ? b->y : y0;
            x1 = b->x + b->w > x1 ? b->x + b->w : x1;
            y1 = b->y + b->h > y1 ? b->y + b->h : y1;
        }
        int mg = H / 4;
        x0 = x0 - mg < 0 ? 0 : x0 - mg;
        y0 = y0 - mg < 0 ? 0 : y0 - mg;
        x1 = x1 + mg > w ? w : x1 + mg;
        y1 = y1 + mg > h ? h : y1 + mg;
        out->x = x0;
        out->y = y0;
        out->w = x1 - x0;
        out->h = y1 - y0;
    }
    if (members == NULL)
    {
        box_list_free(m);
    }
    return 0;
}



void cell_span(double center, double pitch, int *a, int *b)
{
    *a = (int)floor(center - pitch / 2.0 + 0.5);
    *b = (int)floor(center + pitch / 2.0 + 0.5);
}
int refine_axis(const int *s, const int *e, int n, double *first,
                       double *pitch)
{
    double *d = malloc((size_t)(n - 1) * sizeof(double));
    if (d == NULL)
    {
        return -1;
    }
    double c0 = (s[0] + e[0]) / 2.0;
    double cn = (s[n - 1] + e[n - 1]) / 2.0;
    for (int i = 0; i < n - 1; i++)
    {
        d[i] = (s[i + 1] + e[i + 1]) / 2.0 - (s[i] + e[i]) / 2.0;
    }
    for (int i = 1; i < n - 1; i++)
    {
        double v = d[i];
        int j = i - 1;
        while (j >= 0 && d[j] > v)
        {
            d[j + 1] = d[j];
            j--;
        }
        d[j + 1] = v;
    }
    double med = d[(n - 1) / 2];
    free(d);
    int cnt = n;
    if (med > 0)
    {
        int k = (int)((cn - c0) / med + 0.5) + 1;
        if (k >= 2 && k <= 2 * n)
        {
            cnt = k;
        }
    }
    *first = c0;
    *pitch = (cn - c0) / (cnt - 1);
    return cnt;
}

int find_cells(SDL_Surface *grid_surface, struct grid_cells *out)
{
    if (grid_surface == NULL || out == NULL)
    {
        return -1;
    }
    int w = grid_surface->w;
    int h = grid_surface->h;
    int count = 0;
    int *labels = label_components(grid_surface, &count);
    if (labels == NULL || count == 0)
    {
        free(labels);
        return -1;
    }
    struct box_list bl;
    int err = get_boxes(labels, w, h, count, &bl);
    free(labels);
    if (err != 0)
    {
        return -1;
    }
    int H = letter_height(&bl, NULL, 1, min_letter_h(grid_surface), h);
    int *rp = calloc((size_t)h, sizeof(int));
    int *cp = calloc((size_t)w, sizeof(int));
    if (H == 0 || rp == NULL || cp == NULL)
    {
        free(rp);
        free(cp);
        box_list_free(&bl);
        return -1;
    }
    int n_kept = 0;
    for (size_t i = 0; i < bl.len; i++)
    {
        const struct box *b = bl.items + i;
        if (!is_letter_like(b, H))
        {
            continue;
        }
        for (int y = b->y; y < b->y + b->h; y++)
        {
            rp[y]++;
        }
        for (int x = b->x; x < b->x + b->w; x++)
        {
            cp[x]++;
        }
        n_kept++;
    }
    int *rs = NULL;
    int *re = NULL;
    int *cs = NULL;
    int *ce = NULL;
    int rows = find_bands(rp, h, &rs, &re);
    int cols = find_bands(cp, w, &cs, &ce);
    box_list_free(&bl);
    free(rp);
    free(cp);
    double cy0 = 0;
    double py = 0;
    double cx0 = 0;
    double px = 0;
    if (rows >= 5 && cols >= 5)
    {
        rows = refine_axis(rs, re, rows, &cy0, &py);
        cols = refine_axis(cs, ce, cols, &cx0, &px);
    }
    free(rs);
    free(re);
    free(cs);
    free(ce);
    if (rows < 5 || cols < 5 || n_kept * 5 < rows * cols * 4)
    {
        return -1;
    }
    struct box *cells = malloc((size_t)rows * cols * sizeof(struct box));
    if (cells == NULL)
    {
        return -1;
    }
    for (int r = 0; r < rows; r++)
    {
        int y0;
        int y1;
        cell_span(cy0 + r * py, py, &y0, &y1);
        for (int c = 0; c < cols; c++)
        {
            int x0;
            int x1;
            cell_span(cx0 + c * px, px, &x0, &x1);
            if (x1 <= x0 || y1 <= y0)
            {
                free(cells);
                return -1;
            }
            struct box *cell = cells + r * cols + c;
            cell->x = x0;
            cell->y = y0;
            cell->w = x1 - x0;
            cell->h = y1 - y0;
        }
    }
 
    out->rows = rows;
    out->cols = cols;
    out->cells = cells;
    return 0;
}
int gap_1d(int a0, int a1, int b0, int b1)
{
    int lo = a0 > b0 ? a0 : b0;
    int hi = a1 < b1 ? a1 : b1;
    return lo > hi ? lo - hi : 0;
}

int pick_text_cluster(const struct box_list *bl,
                             const struct box *grid, int H,
                             struct box *out)
{
    size_t *idx = malloc((bl->len + 1) * sizeof(size_t));
    size_t n = 0;
    if (idx == NULL)
    {
        return -1;
    }
    for (size_t i = 0; i < bl->len; i++)
    {
        if (is_letter_like(bl->items + i, H)
            && !box_in_region(bl->items + i, grid))
        {
            idx[n++] = i;
        }
    }
    if (n < 3 || n > 6000)
    {
        free(idx);
        return -1;
    }
    size_t *par = malloc(2 * n * sizeof(size_t));
    if (par == NULL)
    {
        free(idx);
        return -1;
    }
    size_t *cnt = par + n;
    for (size_t i = 0; i < n; i++)
    {
        par[i] = i;
        cnt[i] = 0;
    }
    for (size_t i = 0; i < n; i++)
    {
        const struct box *a = bl->items + idx[i];
        for (size_t j = i + 1; j < n; j++)
        {
            const struct box *b = bl->items + idx[j];
            int hg = gap_1d(a->x, a->x + a->w, b->x, b->x + b->w);
            int vg = gap_1d(a->y, a->y + a->h, b->y, b->y + b->h);
            if (hg <= 10 * H && vg * 10 <= 22 * H)
            {
                par[uf_find(par, i)] = uf_find(par, j);
            }
        }
    }
    for (size_t i = 0; i < n; i++)
    {
        cnt[uf_find(par, i)]++;
    }
    size_t best = 0;
    for (size_t r = 1; r < n; r++)
    {
        if (cnt[r] > cnt[best])
        {
            best = r;
        }
    }
    if (cnt[best] < 3)
    {
        free(par);
        free(idx);
        return -1;
    }
    int x0 = bl->items[idx[0]].x;
    int y0 = bl->items[idx[0]].y;
    int x1 = x0;
    int y1 = y0;
    int first = 1;
    for (size_t i = 0; i < n; i++)
    {
        if (uf_find(par, i) != best)
        {
            continue;
        }
        const struct box *b = bl->items + idx[i];
        x0 = first || b->x < x0 ? b->x : x0;
        y0 = first || b->y < y0 ? b->y : y0;
        x1 = first || b->x + b->w > x1 ? b->x + b->w : x1;
        y1 = first || b->y + b->h > y1 ? b->y + b->h : y1;
        first = 0;
    }
    free(par);
    free(idx);
    out->x = x0;
    out->y = y0;
    out->w = x1 - x0;
    out->h = y1 - y0;
    return 0;
}

int find_word_list(SDL_Surface *surface, const struct box *grid,
                   struct box *out, int *labels, int count)
{
    if (!surface || !grid || !out || !labels || count <= 0)
    {
        return -1;
    }
    int w = surface->w;
    int h = surface->h;
    struct box_list bl;
    if (get_boxes(labels, w, h, count, &bl) != 0)
    {
        return -1;
    }
    int H = letter_height(&bl, grid, 0, min_letter_h(surface), surface->h);
    int status = -1;
    if (H > 0)
    {
        status = pick_text_cluster(&bl, grid, H, out);
    }
    box_list_free(&bl);
    return status;
}

SDL_Surface *crop(SDL_Surface *surface, const struct box *b)
{
    if (surface == NULL || b == NULL || b->w <= 0 || b->h <= 0
        || b->x < 0 || b->y < 0
        || b->x + b->w > surface->w || b->y + b->h > surface->h)
    {
        return NULL;
    }
 
    SDL_Surface *res = SDL_CreateRGBSurfaceWithFormat(
        0, b->w, b->h, surface->format->BitsPerPixel,
        surface->format->format);
    if (res == NULL)
    {
        return NULL;
    }
 
    for (int y = 0; y < b->h; y++)
    {
        for (int x = 0; x < b->w; x++)
        {
            set_pixel(res, x, y, get_pixel(surface, b->x + x, b->y + y));
        }
    }
    return res;
}

int find_bands(const int *proj, int len, int **starts, int **ends)
{
    *starts = NULL;
    *ends = NULL;
    int n = 0;
    int inside = 0;
    for (int i = 0; i < len; i++)
    {
        int on = proj[i] > 0; //we assume here that there is no noise
        if (on && !inside)
        {
            n++;
        }
        inside = on;
    }
    if (n == 0)
    {
        return 0;
    }
    *starts = malloc((size_t)n * sizeof(int));
    if (*starts == NULL)
    {
        return -1;
    }
    *ends = malloc((size_t)n * sizeof(int));
    if (*ends == NULL)
    {
        free(*starts);
        *starts = NULL;
        return -1;
    }
    int k = 0;
    inside = 0;
    for (int i = 0; i < len; i++)
    {
        int on = proj[i] > 0;
        if (on && !inside)
        {
            (*starts)[k] = i;
        }
        if (!on && inside)
        {
            (*ends)[k] = i - 1;
            k++;
        }
        inside = on;
    }
    if (inside)
    {
        (*ends)[k] = len - 1;
    }
    return n;

}

int split_bands(SDL_Surface *s, int by_rows, struct box_list *out)
{
    if (s == NULL || out == NULL)
    {
        return -1;
    }
    out->items = NULL;
    out->len = 0;
 
    int w = s->w;
    int h = s->h;
    int len;
    if (by_rows)
    {
        len = h;
    }
    else
    {
        len = w;
    }
    int *proj = calloc((size_t)len, sizeof(int));
    if (proj == NULL)
    {
        return -1;
    }
    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            if (get_gray(s, x, y) < 128)
            {
                if (by_rows)
                {
                    proj[y]++;
                }
                else
                {
                    proj[x]++;
                }
            }
        }
    }

    int *starts = NULL;
    int *ends = NULL;
    int n = find_bands(proj, len, &starts, &ends);
    free(proj);
    if (n <= 0)
    {
        return -1;
    }
    struct box *items = malloc((size_t)n * sizeof(struct box));
    if (items == NULL)
    {
        free(starts);
        free(ends);
        return -1;
    }
    for (int i = 0; i < n; i++)
    {
        int x0,x1,y0,y1;
        if (by_rows)
        {
            x0 = 0;
            x1 = w-1;
            y0=starts[i];
            y1=ends[i];
        }
        else
        {
            x0 = starts[i];
            x1 = ends[i];
            y0 = 0;
            y1 = h-1;
        }
        int min_x = w;
        int max_x = -1;
        int min_y = h;
        int max_y = -1;
        for (int y = y0; y <= y1; y++)
        {
            for (int x = x0; x <= x1; x++)
            {
                if (get_gray(s, x, y) >= 128)
                {
                    continue;
                }
                if (x < min_x)
                {
                    min_x = x;
                }
                if (x > max_x)
                {
                    max_x = x;
                }
                if (y < min_y)
                {
                    min_y = y;
                }
                if (y > max_y)
                {
                    max_y = y;
                }
            }
        }
        if (max_x < min_x || max_y < min_y)
        {
            free(starts);
            free(ends);
            free(items);
            return -1;
        }
        items[i].x = min_x;
        items[i].y = min_y;
        items[i].w = max_x - min_x + 1;
        items[i].h = max_y - min_y + 1;
    }
    free(starts);
    free(ends);
 
    out->items = items;
    out->len = (size_t)n;
    return 0;
}
int split_words(SDL_Surface *list_surface, struct box_list *out)
{
    return split_bands(list_surface, 1, out);
}
int ink_box_in_cols(SDL_Surface *s, int x0, int x1, struct box *out)
{
    int min_x = x1;
    int max_x = -1;
    int min_y = s->h;
    int max_y = -1;
    for (int y = 0; y < s->h; y++)
    {
        for (int x = x0; x < x1; x++)
        {
            if (get_gray(s, x, y) >= 128)
            {
                continue;
            }
            if (x < min_x)
            {
                min_x = x;
            }
            if (x > max_x)
            {
                max_x = x;
            }
            if (y < min_y)
            {
                min_y = y;
            }
            if (y > max_y)
            {
                max_y = y;
            }
        }
    }
    if (max_x < 0)
    {
        return -1;
    }
    out->x = min_x;
    out->y = min_y;
    out->w = max_x - min_x + 1;
    out->h = max_y - min_y + 1;
    return 0;
}

void merge_fragments(struct box_list *bl, int H)
{
    size_t n = 0;
    for (size_t i = 0; i < bl->len; i++)
    {
        struct box cur = bl->items[i];
        if (n > 0)
        {
            struct box *p = bl->items + n - 1;
            int gap = cur.x - (p->x + p->w);
            int merged_w = cur.x + cur.w - p->x;
            int narrow = p->w * 4 < H || cur.w * 4 < H;
            if (narrow && gap * 100 <= 10 * H && merged_w * 10 <= 12 * H)
            {
                int y0 = p->y < cur.y ? p->y : cur.y;
                int y1 = p->y + p->h > cur.y + cur.h
                    ? p->y + p->h : cur.y + cur.h;
                p->w = merged_w;
                p->y = y0;
                p->h = y1 - y0;
                continue;
            }
        }
        bl->items[n++] = cur;
    }
    bl->len = n;
}
int piece_count(const struct box *b, int H)
{
    if (b->w * 10 <= H * 14)
    {
        return 1;
    }
    int n = (int)((double)b->w / (0.75 * H) + 0.5);
    return n < 2 ? 2 : n;
}
int has_stem(SDL_Surface *word, const struct box *b, int H)
{
    for (int x = b->x; x < b->x + b->w; x++)
    {
        int ink = 0;
        for (int y = b->y; y < b->y + b->h; y++)
        {
            if (get_gray(word, x, y) < 128)
            {
                ink++;
            }
        }
        if (ink * 10 >= H * 8)
        {
            return 1;
        }
    }
    return 0;
}

int piece_push(struct box_list *l, size_t *cap, struct box b)
{
    if (l->len == *cap)
    {
        size_t n = *cap == 0 ? 16 : *cap * 2;
        struct box *p = realloc(l->items, n * sizeof(struct box));
        if (p == NULL)
        {
            return -1;
        }
        l->items = p;
        *cap = n;
    }
    l->items[l->len++] = b;
    return 0;
}
int stem_cut(const int *proj, struct box b, int H)
{
    for (int x = b.x + 1; x < b.x + b.w - 1; x++)
    {
        if (proj[x] * 100 > H * 15)
        {
            continue;
        }
        int wl = x - b.x;
        int wr = b.x + b.w - x;
        int small = wl < wr ? wl : wr;
        if (small * 10 > H * 4 || small * 10 < H * 1)
        {
            continue;
        }
        int ml = 0;
        int mr = 0;
        for (int c = b.x; c < x; c++)
        {
            ml = proj[c] > ml ? proj[c] : ml;
        }
        for (int c = x + 1; c < b.x + b.w; c++)
        {
            mr = proj[c] > mr ? proj[c] : mr;
        }
        if (ml * 10 >= H * 4 && mr * 10 >= H * 4)
        {
            return x;
        }
    }
    return -1;
}

int cut_box(SDL_Surface *word, const int *proj, struct box b, int H,
            struct box_list *res, size_t *cap)
{
    int cut = -1;
    if (b.w * 10 >= H * 11 && b.w * 10 <= H * 14)
    {
        cut = stem_cut(proj, b, H);
    }
    if (b.w * 10 > H * 14)
    {
        int lo = b.x + H / 2;
        int hi = b.x + b.w - H / 2;
        int mid = b.x + b.w / 2;
        int best = -1;
        for (int x = lo; x <= hi; x++)
        {
            if (best < 0 || proj[x] < proj[best]
                || (proj[x] == proj[best] && abs(x - mid) < abs(best - mid)))
            {
                best = x;
            }
        }
        if (best >= 0 && proj[best] * 10 <= H * 3)
        {
            cut = best;
        }
        else if (b.w * 10 > H * 16)
        {
            int n = piece_count(&b, H);
            int e = b.x + b.w / n;
            int half = b.w / n / 5 < 1 ? 1 : b.w / n / 5;
            cut = e;
            for (int x = e - half; x <= e + half; x++)
            {
                if (x > b.x && x < b.x + b.w - 1 && proj[x] < proj[cut])
                {
                    cut = x;
                }
            }
        }
        else if (best >= 0 && has_stem(word, &b, H))
        {
            cut = best;
        }
    }
    struct box left;
    struct box right;
    if (cut < 0 || ink_box_in_cols(word, b.x, cut, &left) != 0
        || ink_box_in_cols(word, cut, b.x + b.w, &right) != 0)
    {
        return piece_push(res, cap, b);
    }
    if (cut_box(word, proj, left, H, res, cap) != 0)
    {
        return -1;
    }
    return cut_box(word, proj, right, H, res, cap);
}

int split_wide(SDL_Surface *word, struct box_list *bl, int H)
{
    int wide = 0;
    for (size_t i = 0; i < bl->len; i++)
    {
        wide |= bl->items[i].w * 10 > H * 14;
    }
    if (!wide)
    {
        return 0;
    }
    int *proj = calloc((size_t)word->w, sizeof(int));
    if (proj == NULL)
    {
        return -1;
    }
    for (int y = 0; y < word->h; y++)
    {
        for (int x = 0; x < word->w; x++)
        {
            if (get_gray(word, x, y) < 128)
            {
                proj[x]++;
            }
        }
    }
    struct box_list res = { NULL, 0 };
    size_t cap = 0;
    for (size_t i = 0; i < bl->len; i++)
    {
        if (cut_box(word, proj, bl->items[i], H, &res, &cap) != 0)
        {
            free(res.items);
            free(proj);
            return -1;
        }
    }
    free(bl->items);
    *bl = res;
    free(proj);
    return 0;
}

int median_height(const struct box_list *bl)
{
    int h[256];
    size_t n = bl->len < 256 ? bl->len : 256;
    for (size_t i = 0; i < n; i++)
    {
        h[i] = bl->items[i].h;
    }
    for (size_t a = 1; a < n; a++)
    {
        int v = h[a];
        size_t b = a;
        while (b > 0 && h[b - 1] > v)
        {
            h[b] = h[b - 1];
            b--;
        }
        h[b] = v;
    }
    return n == 0 ? 0 : h[n / 2];
}
int split_letters(SDL_Surface *word_surface, struct box_list *out)
{
    if (split_bands(word_surface, 0, out) != 0)
    {
        return -1;
    }
    int H = median_height(out);
    if (H <= 0)
    {
        H = word_surface->h;
    }
    merge_fragments(out, H);
    if (split_wide(word_surface, out, H) != 0 || out->len == 0)
    {
        box_list_free(out);
        return -1;
    }
    return 0;
}



int auto_min_area(SDL_Surface *s)
{
    int count = 0;
    int *labels = label_components(s, &count);
    if (labels == NULL || count == 0)
    {
        free(labels);
        return 4;
    }
    struct box_list bl;
    bl.items = NULL;
    bl.len = 0;
    bl = component_boxes(labels, s->w, s->h, count, bl);
    free(labels);
    if (bl.items == NULL)
    {
        return 4;
    }
    int H = letter_height(&bl, NULL, 1, min_letter_h(s), s->h);
    box_list_free(&bl);
    if (H == 0)
    {
        return 4;
    }
    int result = H * H / 20;
    return result < 4 ? 4 : result;
    box_list_free(&bl);
    return result;
}
double area_value(SDL_Surface *s, int x, int y, double scale_x,double scale_y)
{
    double sx0 = x * scale_x;
    double sx1 = (x + 1) * scale_x;
    double sy0 = y * scale_y;
    double sy1 = (y + 1) * scale_y;
    int i_end = (int)ceil(sx1);
    int j_end = (int)ceil(sy1);
    double sum = 0;
    double wsum = 0;

    if (i_end > s->w)
    {
        i_end = s->w;
    }
    if (j_end > s->h)
    {
        j_end = s->h;
    }
    for (int j = (int)sy0; j < j_end; j++)
    {
        double wy = fmin(j + 1, sy1) - fmax(j, sy0);
        for (int i = (int)sx0; i < i_end; i++)
        {
            double wx = fmin(i + 1, sx1) - fmax(i, sx0);
            sum += get_gray(s, i, j) * wx * wy;
            wsum += wx * wy;
        }
    }
    if (wsum <= 0)
    {
        return get_gray(s, (int)sx0 < s->w ? (int)sx0 : s->w - 1,
                        (int)sy0 < s->h ? (int)sy0 : s->h - 1);
    }
    return sum / wsum;
}

double bilinear_value(SDL_Surface *s, int x, int y, double scale_x,double scale_y)
{
    int w = s->w;
    int h = s->h;
    double sx = (x + 0.5) * scale_x - 0.5;
    double sy = (y + 0.5) * scale_y - 0.5;
    if (sx < 0)
    {
        sx = 0;
    }
    if (sx > w - 1)
    {
        sx = w - 1;
    }
    if (sy < 0)
    {
        sy = 0;
    }
    if (sy > h - 1)
    {
        sy = h - 1;
    }
    int x0 = (int)sx;
    int y0 = (int)sy;
    int x1 = x0 + 1 > w - 1 ? w - 1 : x0 + 1;
    int y1 = y0 + 1 > h - 1 ? h - 1 : y0 + 1;
    double fx = sx - x0;
    double fy = sy - y0;
    double top = get_gray(s, x0, y0) * (1 - fx) + get_gray(s, x1, y0) * fx;
    double bot = get_gray(s, x0, y1) * (1 - fx) + get_gray(s, x1, y1) * fx;
    return top * (1 - fy) + bot * fy;
}



SDL_Surface *resize(SDL_Surface *surface, int new_w, int new_h)
{
    if (surface == NULL || new_w <= 0 || new_h <= 0)
    {
        return NULL;
    }
    SDL_Surface *res = SDL_CreateRGBSurfaceWithFormat(
        0, new_w, new_h, surface->format->BitsPerPixel,
        surface->format->format);
    if (res == NULL)
    {
        return NULL;
    }
    double scale_x = (double)surface->w / new_w;
    double scale_y = (double)surface->h / new_h;
    int shrink = scale_x > 1 || scale_y > 1;

    for (int y = 0; y < new_h; y++)
    {
        for (int x = 0; x < new_w; x++)
        {
            double value;
            if (shrink)
            {
                value = area_value(surface, x, y, scale_x, scale_y);
            }
            else
            {
                value = bilinear_value(surface, x, y, scale_x, scale_y);
            }
            Uint8 v = (Uint8)(value + 0.5);
            set_pixel(res, x, y, SDL_MapRGB(res->format, v, v, v));
        }
    }
    return res;
        
}

void mark_lines(const int *count, int len, int full,unsigned char *kill)
{
    for (int i =0; i< len; i++)
    {
        if (count[i] * 100 < full * 85)
        {
            continue;
        }
        for (int k = i - 1; k <= i + 1; k++)
        {
            if (k >= 0 && k < len)
            {
                kill[k] = 1;
            }
        }
    }

}
int erase_lines(SDL_Surface *s)
{
    int w = s->w;
    int h = s->h;
    int *rows = calloc((size_t)h, sizeof(int));
    int *cols = calloc((size_t)w, sizeof(int));
    unsigned char *kill_r = calloc((size_t)h, 1);
    unsigned char *kill_c = calloc((size_t)w, 1);
    int status = -1;

    if (rows && cols && kill_r && kill_c)
    {
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                if (get_gray(s, x, y) < 128)
                {
                    rows[y]++;
                    cols[x]++;
                }
            }
        }
        mark_lines(rows, h, w, kill_r);
        mark_lines(cols, w, h, kill_c);
        Uint32 white = SDL_MapRGB(s->format, 255, 255, 255);
        for (int y = 0; y < h; y++)
        {
            for (int x =0; x<w; x++)
            {
                if (kill_r[y] || kill_c[x])
                {
                    set_pixel(s, x, y, white);
                }
            }
        }
        status = 0;
        
    }
    free(rows);
    free(cols);
    free(kill_r);
    free(kill_c);
    return status;
}


int keep_main_components(SDL_Surface *s)
{
    int w = s->w;
    int h = s->h;
    int count = 0;
    int *labels = label_components(s, &count);
    if (labels == NULL)
    {
        return -1;
    }
    if (count == 0)
    {
        free(labels);
        return 0;
    }
    struct box_list bl;
    bl.items = NULL;
    bl.len = 0;
    bl = component_boxes(labels, w, h, count, bl);
    long *area = calloc((size_t)count, sizeof(long));
    unsigned char *keep = calloc((size_t)count, 1);
    unsigned char *central = calloc((size_t)count, 1);
    if (bl.items == NULL || area == NULL || keep == NULL || central == NULL)
    {
        free(labels);
        box_list_free(&bl);
        free(area);
        free(keep);
        free(central);
        return -1;
    }
    for (int i = 0; i < w * h; i++)
    {
        if (labels[i] > 0)
        {
            area[labels[i] - 1]++;
        }
    }
    int best = -1;
    int best_any = 0;
    for (size_t i = 0; i < bl.len; i++)
    {
        const struct box *b = bl.items + i;
        int cx2 = 2 * b->x + b->w;
        int cy2 = 2 * b->y + b->h;
        central[i] = cx2 * 100 >= w * 2 * 15
            && cx2 * 100 <= w * 2 * (100 - 15)
            && cy2 * 100 >= h * 2 * 15
            && cy2 * 100 <= h * 2 * (100 - 15);
        if (area[i] > area[best_any])
        {
            best_any = i;
        }
        if (central[i] && (best < 0 || area[i] > area[best]))
        {
            best = i;
        }
    }
    if (best < 0)
    {
        best = best_any;
    }
    for (int i = 0; i < count; i++)
    {
        keep[i] = i == best || (central[i]
            && area[i] * 100 >= area[best] * 10);
    }
    Uint32 white = SDL_MapRGB(s->format, 255, 255, 255);
    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            int l = labels[y * w + x];
            if (l > 0 && !keep[l - 1])
            {
                set_pixel(s, x, y, white);
            }
        }
    }
    free(labels);
    box_list_free(&bl);
    free(area);
    free(keep);
    free(central);
    return 0;
}

int ink_bounds(SDL_Surface *s, struct box *out)
{
    int min_x = s->w;
    int min_y = s->h;
    int max_x = -1;
    int max_y = -1;
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            if (get_gray(s, x, y) < 128)
            {
                if (x < min_x) min_x = x;
                if (y < min_y) min_y = y;
                if (x > max_x) max_x = x;
                if (y > max_y) max_y = y;
            }
        }
    }
    if (max_x < min_x || max_y < min_y)
    {
        return -1;
    }
    out->x = min_x;
    out->y = min_y;
    out->w = max_x - min_x + 1;
    out->h = max_y - min_y + 1;
    return 0;
}


SDL_Surface *extract_core(SDL_Surface *surface, const struct box *b,int size, int cell_mode)
{
    if (surface == NULL || b == NULL || size <= 0 ||
        b->x < 0 || b->y < 0 || b->w <= 0 || b->h <= 0 ||
        b->x + b->w > surface->w || b->y + b->h > surface->h)
    {
        return NULL;
    }
    SDL_Surface *crop_surface = crop(surface, b);
    if (crop_surface == NULL)
    {
        return NULL;
    }
    if (cell_mode && (erase_lines(crop_surface) != 0 || keep_main_components(crop_surface) != 0))
    {
        SDL_FreeSurface(crop_surface);
        return NULL;
    }
    struct box tight_box;
    if (ink_bounds(crop_surface, &tight_box) != 0)
    {
        SDL_FreeSurface(crop_surface);
        return NULL;
    }
    SDL_Surface *tight = crop(crop_surface, &tight_box);
    SDL_FreeSurface(crop_surface);
    if (tight == NULL)
    {
        return NULL;
    }
    int max_dim = tight->h;
    if (tight->w > tight->h)
    {
        max_dim = tight->w;
    }
    int padding = (int)(max_dim * 0.15 + 0.5);
    int square_size = max_dim + 2 * padding;
    SDL_Surface *square = SDL_CreateRGBSurfaceWithFormat(
        0, square_size, square_size, 32, SDL_PIXELFORMAT_RGBA32);
    if (square == NULL)
    {
        SDL_FreeSurface(tight);
        return NULL;
    }
    SDL_FillRect(square, NULL, SDL_MapRGBA(square->format, 255, 255, 255, 255));
    SDL_Rect dst = {(square_size - tight->w) / 2,
                    (square_size - tight->h) / 2, tight->w, tight->h};
    if (SDL_BlitSurface(tight, NULL, square, &dst) != 0)
    {
        SDL_FreeSurface(tight);
        SDL_FreeSurface(square);
        return NULL;
    }
    SDL_FreeSurface(tight);
    SDL_Surface *result = resize(square, size, size);
    SDL_FreeSurface(square);
    return result;
}
                                 
                            




SDL_Surface *extract_letter(SDL_Surface *surface, const struct box *b, int size)
{
    return extract_core(surface, b, size, 0);
}

SDL_Surface *extract_cell_letter(SDL_Surface *surface, const struct box *b,
                                 int size)
{
    return extract_core(surface, b, size, 1);
}

SDL_Surface *to_gray8(SDL_Surface *s)
{
    SDL_Surface *g = SDL_CreateRGBSurfaceWithFormat(
        0, s->w, s->h, 8, SDL_PIXELFORMAT_INDEX8);
    if (g == NULL)
    {
        return NULL;
    }
    SDL_Color pal[256];
    for (int i = 0; i < 256; i++)
    {
        pal[i].r = (Uint8)i;
        pal[i].g = (Uint8)i;
        pal[i].b = (Uint8)i;
        pal[i].a = 255;
    }
    if (SDL_SetPaletteColors(g->format->palette, pal, 0, 256) != 0)
    {
        SDL_FreeSurface(g);
        return NULL;
    }
    for (int y = 0; y < s->h; y++)
    {
        Uint8 *row = (Uint8 *)g->pixels + y * g->pitch;
        for (int x = 0; x < s->w; x++)
        {
            row[x] = (Uint8)get_gray(s, x, y);
        }
    }
    return g;
}


int save_letter(SDL_Surface *s, const struct box *b, int size,
                int cell_mode, const char *path)
{
    SDL_Surface *letter;
    if (cell_mode)
    {
        letter = extract_cell_letter(s, b, size);
    }
    else
    {
        letter = extract_letter(s, b, size);
    }
    if (letter == NULL)
    {
        return 1;
    }
    SDL_Surface *gray = to_gray8(letter);
    SDL_FreeSurface(letter);
    if (gray == NULL)
    {
        return -1;
    }
    int status = SDL_SaveBMP(gray, path);
    SDL_FreeSurface(gray);
    return status == 0 ? 0 : -1;
}

int save_letters(const char *dir, SDL_Surface *grid_surface,
                 const struct grid_cells *cells,
                 SDL_Surface *list_surface,
                 const struct box_list *words, int size)
{
    if (dir == NULL || grid_surface == NULL || cells == NULL
        || list_surface == NULL || words == NULL || size <= 0)
    {
        return -1;
    }
    char path[512];
    int skipped = 0;
    if (mkdir(dir, 0755) != 0 && errno != EEXIST)
    {
        return -1;
    }
    for (int r = 0; r < cells->rows; r++)
    {
        for (int c = 0; c < cells->cols; c++)
        {
            int n = snprintf(path, 512,
                "%s/grid_r%02d_c%02d.bmp", dir, r, c);
            if (n < 0 || n >= 512)
            {
                return -1;
            }
            const struct box *b = cells->cells + r * cells->cols + c;
            int st = save_letter(grid_surface, b, size, 1, path);
            if (st < 0)
            {
                return -1;
            }
            skipped += st;
        }
    }
    for (size_t i = 0; i < words->len; i++)
    {
        SDL_Surface *word = crop(list_surface, &words->items[i]);
        if (word == NULL)
        {
            return -1;
        }
 
        struct box_list letters;
        if (split_letters(word, &letters) != 0)
        {
            SDL_FreeSurface(word);
            return -1;
        }
        for (size_t j = 0; j < letters.len; j++)
        {
            int n = snprintf(path, 512, "%s/word_%02d_l%02d.bmp",
                             dir, (int)i, (int)j);
            int st = -1;
            if (n > 0 && n < 512)
            {
                st = save_letter(word, &letters.items[j], size, 0, path);
            }
            if (st < 0)
            {
                box_list_free(&letters);
                SDL_FreeSurface(word);
                return -1;
            }
            skipped += st;
        }
        box_list_free(&letters);
        SDL_FreeSurface(word);
    }
    return skipped;

}

void box_list_free(struct box_list *l) {
    if (l == NULL) {
        return;
    }
    if (l->items != NULL) {
        free(l->items);
        l->items = NULL;
    }
    l->len = 0;
}
void grid_cells_free(struct grid_cells *g) {
    if (g == NULL) {
        return;
    }
    if (g->cells != NULL) {
        free(g->cells);
        g->cells = NULL;
    }
    g->rows = 0;
    g->cols = 0;
}

void fill_vector(float *dst, SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            dst[y * s->w + x] = 1.0f - get_gray(s, x, y) / 255.0f;
        }
    }
}

float *letter_to_vector(SDL_Surface *letter)
{
    if (letter == NULL)
    {
        return NULL;
    }
    float *v = malloc((size_t)letter->w * letter->h * sizeof(float));
    if (v == NULL)
    {
        return NULL;
    }
    fill_vector(v, letter);
    return v;
}

float *grid_vectors(SDL_Surface *grid, const struct grid_cells *c,
                    int size)
{
    if (grid == NULL || c == NULL || c->cells == NULL
        || c->rows <= 0 || c->cols <= 0 || size <= 0)
    {
        return NULL;
    }
    size_t n = (size_t)size * size;
    size_t total = (size_t)c->rows * c->cols;
    float *data = calloc(total * n, sizeof(float));
    if (data == NULL)
    {
        return NULL;
    }
    for (size_t i = 0; i < total; i++)
    {
        SDL_Surface *l = extract_cell_letter(grid, c->cells + i, size);
        if (l == NULL)
        {
            continue;
        }
        fill_vector(data + i * n, l);
        SDL_FreeSurface(l);
    }
    return data;
}
void word_vectors_free(struct word_vectors *w, size_t n)
{
    if (w == NULL)
    {
        return;
    }
    for (size_t i = 0; i < n; i++)
    {
        free(w[i].data);
    }
    free(w);
}

int word_vectors_build(SDL_Surface *list, const struct box_list *words,
                       int size, struct word_vectors **out)
{
    if (out != NULL)
    {
        *out = NULL;
    }
    if (list == NULL || words == NULL || words->len == 0
        || out == NULL || size <= 0)
    {
        return -1;
    }
    size_t n = (size_t)size * size;
    struct word_vectors *res = calloc(words->len, sizeof(*res));
    if (res == NULL)
    {
        return -1;
    }
    for (size_t i = 0; i < words->len; i++)
    {
        SDL_Surface *word = crop(list, &words->items[i]);
        if (word == NULL)
        {
            word_vectors_free(res, words->len);
            return -1;
        }
        struct box_list letters;
        if (split_letters(word, &letters) != 0)
        {
            SDL_FreeSurface(word);
            word_vectors_free(res, words->len);
            return -1;
        }
        res[i].data = calloc(letters.len * n, sizeof(float));
        if (res[i].data == NULL)
        {
            box_list_free(&letters);
            SDL_FreeSurface(word);
            word_vectors_free(res, words->len);
            return -1;
        }
        res[i].nletters = letters.len;
        for (size_t j = 0; j < letters.len; j++)
        {
            SDL_Surface *l = extract_letter(word, &letters.items[j], size);
            if (l == NULL)
            {
                continue;
            }
            fill_vector(res[i].data + j * n, l);
            SDL_FreeSurface(l);
        }
        box_list_free(&letters);
        SDL_FreeSurface(word);
    }
    *out = res;
    return 0;
}

void layout_free(struct layout *l)
{
    if (l == NULL)
    {
        return;
    }
    if (l->letters != NULL)
    {
        for (size_t i = 0; i < l->words.len; i++)
        {
            box_list_free(l->letters + i);
        }
        free(l->letters);
        l->letters = NULL;
    }
    box_list_free(&l->words);
    grid_cells_free(&l->cells);
}

void shift_box(struct box *b, int dx, int dy)
{
    b->x += dx;
    b->y += dy;
}
int find_regions(SDL_Surface *bin, struct layout *out)
{
    int count = 0;
    int *labels = label_components(bin, &count);
    if (labels == NULL)
    {
        return LAYOUT_ERR_MEM;
    }
    int status = LAYOUT_OK;
    if (count == 0 || find_grid(bin, &out->grid, labels, count) != 0)
    {
        status = LAYOUT_ERR_GRID;
    }
    else if (find_word_list(bin, &out->grid, &out->list, labels,
                            count) != 0)
    {
        status = LAYOUT_ERR_WORDS;
    }
    free(labels);
    return status;
}
void clamp_box(struct box *b, int w, int h)
{
    int x1 = b->x + b->w;
    int y1 = b->y + b->h;
    if (b->x < 0)
    {
        b->x = 0;
    }
    if (b->y < 0)
    {
        b->y = 0;
    }
    if (x1 > w)
    {
        x1 = w;
    }
    if (y1 > h)
    {
        y1 = h;
    }
    b->w = x1 - b->x;
    b->h = y1 - b->y;
}

int build_cells(SDL_Surface *bin, struct layout *out)
{
    SDL_Surface *g = crop(bin, &out->grid);
    if (g == NULL)
    {
        return LAYOUT_ERR_GRID;
    }
    int err = find_cells(g, &out->cells);
    SDL_FreeSurface(g);
    if (err != 0)
    {
        return LAYOUT_ERR_CELLS;
    }
    size_t total = (size_t)out->cells.rows * out->cells.cols;
    for (size_t i = 0; i < total; i++)
    {
        struct box *c = out->cells.cells + i;
        shift_box(c, out->grid.x, out->grid.y);
        clamp_box(c, bin->w, bin->h);
    }
    return LAYOUT_OK;
}
int push_box(struct box_list *l, size_t *cap, struct box b)
{
    if (l->len == *cap)
    {
        size_t nc = *cap == 0 ? 16 : *cap * 2;
        struct box *p = realloc(l->items, nc * sizeof(struct box));
        if (p == NULL)
        {
            return -1;
        }
        l->items = p;
        *cap = nc;
    }
    l->items[l->len++] = b;
    return 0;
}

int list_letter_height(SDL_Surface *list)
{
    int count = 0;
    int *labels = label_components(list, &count);
    if (labels == NULL || count == 0)
    {
        free(labels);
        return 0;
    }
    struct box_list bl;
    int err = get_boxes(labels, list->w, list->h, count, &bl);
    free(labels);
    if (err != 0)
    {
        return 0;
    }
    int H = letter_height(&bl, NULL, 1, min_letter_h(list), list->h);
    box_list_free(&bl);
    return H;
}
int word_columns(SDL_Surface *list, int H, int **x0, int **x1)
{
    int *cp = calloc((size_t)list->w, sizeof(int));
    if (cp == NULL)
    {
        return -1;
    }
    for (int y = 0; y < list->h; y++)
    {
        for (int x = 0; x < list->w; x++)
        {
            if (get_gray(list, x, y) < 128)
            {
                cp[x]++;
            }
        }
    }
    int *cs = NULL;
    int *ce = NULL;
    int n = find_bands(cp, list->w, &cs, &ce);
    free(cp);
    *x0 = NULL;
    *x1 = NULL;
    if (n <= 0)
    {
        free(cs);
        free(ce);
        return -1;
    }
    *x0 = malloc((size_t)n * sizeof(int));
    *x1 = malloc((size_t)n * sizeof(int));
    if (*x0 == NULL || *x1 == NULL)
    {
        free(*x0);
        free(*x1);
        free(cs);
        free(ce);
        return -1;
    }
    int k = 0;
    (*x0)[0] = cs[0];
    (*x1)[0] = ce[0];
    for (int i = 1; i < n; i++)
    {
        if ((cs[i] - ce[i - 1] - 1) * 2 >= 3 * H)
        {
            k++;
            (*x0)[k] = cs[i];
        }
        (*x1)[k] = ce[i];
    }
    free(cs);
    free(ce);
    return k + 1;
}

int split_word_list(SDL_Surface *list, struct box_list *out)
{
    if (list == NULL || out == NULL)
    {
        return -1;
    }
    out->items = NULL;
    out->len = 0;
    int *x0 = NULL;
    int *x1 = NULL;
    int H = list_letter_height(list);
    int ncol = H > 0 ? word_columns(list, H, &x0, &x1) : -1;
    if (ncol <= 0)
    {
        return -1;
    }
    size_t cap = 0;
    int status = 0;
    for (int c = 0; c < ncol && status == 0; c++)
    {
        struct box cb;
        cb.x = x0[c];
        cb.y = 0;
        cb.w = x1[c] - x0[c] + 1;
        cb.h = list->h;
        struct box_list lines;
        lines.items = NULL;
        lines.len = 0;
        SDL_Surface *col = crop(list, &cb);
        if (col == NULL || split_bands(col, 1, &lines) != 0)
        {
            status = -1;
        }
        SDL_FreeSurface(col);
        for (size_t i = 0; status == 0 && i < lines.len; i++)
        {
            struct box b = lines.items[i];
            b.x += x0[c];
            status = push_box(out, &cap, b);
        }
        box_list_free(&lines);
    }
    free(x0);
    free(x1);
    if (status != 0 || out->len == 0)
    {
        box_list_free(out);
        return -1;
    }
    return 0;
}

int is_ring(SDL_Surface *bin, const struct box *l, int H)
{
    if (l->h * 10 < H * 7 || l->h * 10 > H * 13)
    {
        return 0;
    }
    if (l->w * 100 < l->h * 80 || l->w * 100 > l->h * 125)
    {
        return 0;
    }
    if (get_gray(bin, l->x + l->w / 2, l->y + l->h / 2) < 128)
    {
        return 0;
    }
    long ink = 0;
    for (int y = l->y; y < l->y + l->h; y++)
    {
        for (int x = l->x; x < l->x + l->w; x++)
        {
            if (get_gray(bin, x, y) < 128)
            {
                ink++;
            }
        }
    }
    return ink * 100 <= 50L * l->w * l->h;
}
int median_height_from(const struct box_list *l, size_t from)
{
    int h[256];
    size_t n = 0;
    for (size_t i = from; i < l->len && n < 256; i++)
    {
        h[n++] = l->items[i].h;
    }
    for (size_t a = 1; a < n; a++)
    {
        int v = h[a];
        size_t b = a;
        while (b > 0 && h[b - 1] > v)
        {
            h[b] = h[b - 1];
            b--;
        }
        h[b] = v;
    }
    return n == 0 ? 0 : h[n / 2];
}
size_t ring_group(const struct box_list *l, const struct box *wb)
{
    size_t best = 0;
    int right = 0;
    for (size_t k = 1; k + 3 <= l->len; k++)
    {
        int r = l->items[k - 1].x + l->items[k - 1].w;
        right = r > right ? r : right;
        if ((right - wb->x) * 10 > wb->h * 13)
        {
            break;
        }
        int gap = l->items[k].x - right;
        int g[64];
        size_t m = 0;
        for (size_t j = k; j + 1 < l->len && m < 64; j++)
        {
            int d = l->items[j + 1].x - (l->items[j].x + l->items[j].w);
            g[m++] = d < 0 ? 0 : d;
        }
        for (size_t a = 1; a < m; a++)
        {
            int v = g[a];
            size_t b = a;
            while (b > 0 && g[b - 1] > v)
            {
                g[b] = g[b - 1];
                b--;
            }
            g[b] = v;
        }
        int med = g[m / 2];
        int hm = median_height_from(l, k);
        int single_letter = k == 1 && l->items[0].h * 10 >= hm * 9
            && l->items[0].h * 10 <= hm * 12
            && l->items[0].w * 10 >= hm * 5 && l->items[0].w * 10 <= hm * 13;
        if (gap * 5 >= wb->h && gap >= med + 2 && gap * 10 >= med * 14
            && !single_letter)
        {
            best = k;
        }
    }
    return best;
}
size_t checkbox_len(SDL_Surface *bin, const struct layout *out, size_t i)
{
    const struct box_list *l = out->letters + i;
    const struct box *wb = out->words.items + i;
    if (l->len >= 2 && is_ring(bin, l->items, wb->h))
    {
        return 1;
    }
    return ring_group(l, wb);
}
int text_x(SDL_Surface *bin, const struct layout *out, size_t i)
{
    size_t k = checkbox_len(bin, out, i);
    return out->letters[i].items[k].x;
}
int strip_checkboxes(SDL_Surface *bin, struct layout *out)
{
    size_t n = out->words.len;
    unsigned char *ring = calloc(3 * n + 3, 1);
    if (ring == NULL)
    {
        return LAYOUT_ERR_MEM;
    }
    unsigned char *drop = ring + n + 1;
    unsigned char *strong = ring + 2 * n + 2;
    for (size_t i = 0; i < n; i++)
    {
        ring[i] = checkbox_len(bin, out, i) > 0;
        strong[i] = ring_group(out->letters + i, out->words.items + i) > 0;
    }
    for (size_t i = 0; i < n; i++)
    {
        if (!ring[i])
        {
            continue;
        }
        size_t same = 0;
        size_t rings = 0;
        size_t strongs = 0;
        int ti = text_x(bin, out, i);
        for (size_t j = 0; j < n; j++)
        {
            int dx = abs(text_x(bin, out, j) - ti);
            int bx = abs(out->words.items[j].x - out->words.items[i].x);
            if (dx * 2 <= out->words.items[i].h
                || bx * 2 <= out->words.items[i].h)
            {
                same++;
                rings += ring[j];
                strongs += strong[j];
            }
        }
        drop[i] = same >= 2 && (rings * 10 >= same * 7
                                || (strong[i] && strongs * 10 >= same * 5));
    }
    for (size_t i = 0; i < n; i++)
    {
        if (!drop[i])
        {
            continue;
        }
        struct box_list *l = out->letters + i;
        size_t k = checkbox_len(bin, out, i);
        memmove(l->items, l->items + k, (l->len - k) * sizeof(struct box));
        l->len -= k;
        struct box *wb = out->words.items + i;
        int right = wb->x + wb->w;
        wb->x = l->items[0].x;
        wb->w = right - wb->x;
    }
    free(ring);
    return LAYOUT_OK;
}
void erase_illustrations(SDL_Surface *bin, const struct box *list)
{
    SDL_Surface *l = crop(bin, list);
    if (l == NULL)
    {
        return;
    }
    int H = list_letter_height(l);
    int count = 0;
    int *labels = H > 0 ? label_components(l, &count) : NULL;
    struct box_list bl = { NULL, 0 };
    if (labels != NULL && count > 0
        && get_boxes(labels, l->w, l->h, count, &bl) == 0)
    {
        Uint32 white = SDL_MapRGB(bin->format, 255, 255, 255);
        for (int y = 0; y < l->h; y++)
        {
            for (int x = 0; x < l->w; x++)
            {
                int lab = labels[y * l->w + x];
                if (lab > 0 && bl.items[lab - 1].h * 10 > H * 15)
                {
                    set_pixel(bin, list->x + x, list->y + y, white);
                }
            }
        }
        box_list_free(&bl);
    }
    free(labels);
    SDL_FreeSurface(l);
}

void drop_short_words(struct layout *out)
{
    int hs[256];
    size_t m = out->words.len < 256 ? out->words.len : 256;
    for (size_t i = 0; i < m; i++)
    {
        hs[i] = out->words.items[i].h;
    }
    for (size_t a = 1; a < m; a++)
    {
        int v = hs[a];
        size_t b = a;
        while (b > 0 && hs[b - 1] > v)
        {
            hs[b] = hs[b - 1];
            b--;
        }
        hs[b] = v;
    }
    int med = m == 0 ? 0 : hs[m / 2];
    size_t k = 0;
    for (size_t i = 0; i < out->words.len; i++)
    {
        int small = out->words.items[i].h * 10 < med * 8;
        int narrow = out->words.items[i].w * 10 < med * 15;
        if (out->letters[i].len < 2 || (small && out->letters[i].len <= 3)
            || (narrow && out->letters[i].len <= 2))
        {
            free(out->letters[i].items);
            continue;
        }
        out->words.items[k] = out->words.items[i];
        out->letters[k] = out->letters[i];
        k++;
    }
    out->words.len = k;
}

void debug_words(const struct layout *out)
{
    for (size_t i = 0; i < out->words.len; i++)
    {
        const struct box *wb = out->words.items + i;
        const struct box_list *l = out->letters + i;
        fprintf(stderr, "word %zu: x=%d h=%d ring_group=%zu |", i, wb->x,
                wb->h, ring_group(l, wb));
        for (size_t j = 0; j < l->len && j < 5; j++)
        {
            fprintf(stderr, " (dx=%d w=%d h=%d)", l->items[j].x - wb->x,
                    l->items[j].w, l->items[j].h);
        }
        fprintf(stderr, "\n");
    }
}
int build_words(SDL_Surface *bin, struct layout *out)
{
    erase_illustrations(bin, &out->list);
    SDL_Surface *l = crop(bin, &out->list);
    if (l == NULL)
    {
        return LAYOUT_ERR_WORDS;
    }
    int err = split_word_list(l, &out->words);
    SDL_FreeSurface(l);
    if (err != 0)
    {
        return LAYOUT_ERR_WORDS;
    }
    for (size_t i = 0; i < out->words.len; i++)
    {
        shift_box(out->words.items + i, out->list.x, out->list.y);
    }
    out->letters = calloc(out->words.len, sizeof(struct box_list));
    if (out->letters == NULL)
    {
        return LAYOUT_ERR_MEM;
    }
    for (size_t i = 0; i < out->words.len; i++)
    {
        const struct box *wb = out->words.items + i;
        SDL_Surface *ws = crop(bin, wb);
        if (ws == NULL || split_letters(ws, out->letters + i) != 0)
        {
            SDL_FreeSurface(ws);
            return LAYOUT_ERR_WORDS;
        }
        SDL_FreeSurface(ws);
        for (size_t j = 0; j < out->letters[i].len; j++)
        {
            shift_box(out->letters[i].items + j, wb->x, wb->y);
        }
    }
    debug_words(out);
    int st = strip_checkboxes(bin, out);
    debug_words(out);
    if (st == LAYOUT_OK)
    {
        drop_short_words(out);
    }
    return st;
}

int analyze_layout(SDL_Surface *bin, struct layout *out)
{
    if (bin == NULL || out == NULL)
    {
        return LAYOUT_ERR_ARG;
    }
    memset(out, 0, sizeof(*out));
    if (bin->format->BytesPerPixel != 4)
    {
        return LAYOUT_ERR_ARG;
    }
    int status = find_regions(bin, out);
    if (status == LAYOUT_OK)
    {
        status = build_cells(bin, out);
    }
    if (status == LAYOUT_OK)
    {
        status = build_words(bin, out);
    }
    if (status != LAYOUT_OK)
    {
        layout_free(out);
    }
    return status;
}

int cell_has_ink(SDL_Surface *bin, const struct box *c)
{
    int mx = c->w / 5;
    int my = c->h / 5;
    for (int y = c->y + my; y < c->y + c->h - my; y++)
    {
        for (int x = c->x + mx; x < c->x + c->w - mx; x++)
        {
            if (get_gray(bin, x, y) < 128)
            {
                return 1;
            }
        }
    }
    return 0;
}

int layout_is_sane(SDL_Surface *bin, const struct layout *l)
{
    if (bin == NULL || l == NULL || l->cells.cells == NULL)
    {
        return 0;
    }
    if (l->cells.rows < 5 || l->cells.cols < 5)
    {
        return 0;
    }
    if (l->words.len == 0 || l->letters == NULL)
    {
        return 0;
    }
    for (size_t i = 0; i < l->words.len; i++)
    {
        if (l->letters[i].len == 0)
        {
            return 0;
        }
    }
    size_t total = (size_t)l->cells.rows * l->cells.cols;
    size_t filled = 0;
    for (size_t i = 0; i < total; i++)
    {
        filled += (size_t)cell_has_ink(bin, l->cells.cells + i);
    }
    return filled * 100 >= total * 85;
}

int analyze_layout_retry(SDL_Surface *bin, int local, struct layout *out,
                         SDL_Surface **work, double *angle)
{
    static const double deltas[] = {0.0, 0.5, -0.5, 1.0, -1.0, 2.0, -2.0};
    if (bin == NULL || out == NULL || work == NULL)
    {
        return LAYOUT_ERR_ARG;
    }
    *work = NULL;
    if (angle != NULL)
    {
        *angle = 0.0;
    }
    int first_status = LAYOUT_ERR_ARG;
    for (size_t i = 0; i < sizeof(deltas) / sizeof(deltas[0]); i++)
    {
        SDL_Surface *s;
        if (deltas[i] == 0.0)
        {
            s = SDL_ConvertSurface(bin, bin->format, 0);
        }
        else
        {
            s = rotate(bin, deltas[i], 255);
            if (s != NULL && binarize(s, local) != 0)
            {
                SDL_FreeSurface(s);
                s = NULL;
            }
        }
        if (s == NULL)
        {
            if (i == 0)
            {
                first_status = LAYOUT_ERR_MEM;
            }
            continue;
        }
        int status = analyze_layout(s, out);
        if (i == 0)
        {
            first_status = status;
        }
        if (status == LAYOUT_OK && layout_is_sane(s, out))
        {
            *work = s;
            if (angle != NULL)
            {
                *angle = deltas[i];
            }
            return LAYOUT_OK;
        }
        if (status == LAYOUT_OK)
        {
            layout_free(out);
        }
        SDL_FreeSurface(s);
    }
    return first_status == LAYOUT_OK ? LAYOUT_ERR_CELLS : first_status;
}

void draw_box(SDL_Surface *s, const struct box *b, Uint32 color,
                     int t)
{
    if (b->w <= 0 || b->h <= 0)
    {
        return;
    }
    for (int k = 0; k < t && k < b->h && k < b->w; k++)
    {
        for (int i = 0; i < b->w; i++)
        {
            set_pixel(s, b->x + i, b->y + k, color);
            set_pixel(s, b->x + i, b->y + b->h - 1 - k, color);
        }
        for (int j = 0; j < b->h; j++)
        {
            set_pixel(s, b->x + k, b->y + j, color);
            set_pixel(s, b->x + b->w - 1 - k, b->y + j, color);
        }
    }
}

int draw_layout_debug(SDL_Surface *src, const struct layout *l,
                      const char *path)
{
    if (src == NULL || l == NULL || path == NULL)
    {
        return -1;
    }
    SDL_Surface *img = SDL_ConvertSurfaceFormat(
        src, SDL_PIXELFORMAT_ARGB8888, 0);
    if (img == NULL)
    {
        return -1;
    }
    int side = img->w < img->h ? img->w : img->h;
    int thick = side / 500 + 1;
    Uint32 red = SDL_MapRGB(img->format, 255, 0, 0);
    Uint32 magenta = SDL_MapRGB(img->format, 255, 0, 255);
    Uint32 blue = SDL_MapRGB(img->format, 0, 90, 255);
    Uint32 green = SDL_MapRGB(img->format, 0, 170, 0);
    Uint32 orange = SDL_MapRGB(img->format, 255, 140, 0);

    draw_box(img, &l->grid, red, thick + 1);
    draw_box(img, &l->list, magenta, thick + 1);
    size_t total = (size_t)l->cells.rows * l->cells.cols;
    if (l->cells.cells != NULL)
    {
        for (size_t i = 0; i < total; i++)
        {
            draw_box(img, l->cells.cells + i, blue, 1);
        }
    }
    for (size_t i = 0; i < l->words.len; i++)
    {
        draw_box(img, l->words.items + i, green, thick);
        if (l->letters == NULL)
        {
            continue;
        }
        for (size_t j = 0; j < l->letters[i].len; j++)
        {
            draw_box(img, l->letters[i].items + j, orange, 1);
        }
    }
    int status = SDL_SaveBMP(img, path);
    SDL_FreeSurface(img);
    return status;
}