#include "decoupage.h"
#include "preprocess.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <math.h>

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



int *label_components(SDL_Surface *surface, int *count)
{
    int * labels = calloc(surface->h * surface->w, sizeof(int));
    if (labels == NULL)
    {
        return NULL;
    }
    int * stack = calloc(surface->w * surface->h, sizeof(int));
    if (stack == NULL)
    {
        free(labels);
        return NULL;
    }
    int top =0;
    int next_label = 0;
    Uint8 val = get_gray(surface, 0, 0);
    for (int y=0; y<surface->h; y++)
    {
        for (int x = 0; x < surface->w; x++)
        {
            val = get_gray(surface, x, y);
            int index = surface->w * y + x;
            if (val >127 || labels[index] != 0)
            {
                continue;
            }
            next_label++;
            labels[index] = next_label;
            stack[top++] = index;

            while (top > 0)
            {
                int cur = stack[--top];
                int cx = cur %surface->w;
                int cy = cur /surface->w;
                for (int dy = -1; dy <=1; dy++)
                {
                    for (int dx = -1; dx <=1; dx++)
                    {
                        int nx = cx +dx;
                        int ny = cy+dy;
                        if (nx < 0 || nx >= surface->w|| ny <0 || ny >= surface->h)
                        {
                            continue;
                        }
                        int new_index = ny * surface->w + nx;
                        if (labels[new_index] != 0 || get_gray(surface, nx, ny) >127)
                        {
                            continue;
                        }
                        labels[new_index] = next_label;
                        stack[top++] = new_index;
                    }
                }
            }
        }
    }
    free(stack);
    *count = next_label;
    return labels;


}
int get_boxes(int *labels, int w, int h, int count,
                     struct box_list *bl)
{
    bl->items = NULL;
    bl->len = 0;
    *bl = component_boxes(labels, w, h, count, *bl);
    if (bl->items == NULL)
    {
        free(labels);
        return -1;
    }
    return 0;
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
    size_t best = 0;
    long best_area = -1;
    for (size_t i = 0; i < bl.len; i++)
    {
        long area = (long)bl.items[i].w * bl.items[i].h;
        if (area > best_area)
        {
            best_area = area;
            best = i;
        }
    }
    *out = bl.items[best];
    box_list_free(&bl);
    return 0;
}

int find_word_list(SDL_Surface *surface, const struct box *grid,struct box *out, int*labels, int count)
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
    int *ws = malloc((size_t)count * 2 * sizeof(int));
    int *rp = calloc((size_t)h, sizeof(int));
    int *cp = calloc((size_t)w, sizeof(int));
    if (ws == NULL || rp == NULL || cp == NULL)
    {
        free(ws);
        free(rp);
        free(cp);
        box_list_free(&bl);
        return -1;
    }
    int *hs = ws + count;
    for (int i = 0; i < count; i++)
    {
        ws[i] = bl.items[i].w;
        hs[i] = bl.items[i].h;
    }
    int med_w = median(ws, count);
    int med_h = median(hs, count);

    int n_kept = 0;
    for (int i = 0; i < count; i++)
    {
        const struct box *b = bl.items + i;
        if (b->h * 2 < med_h || b->h * 2 > med_h * 3
            || b->w * 2 > med_w * 3)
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
    int rows = count_bands(rp, h);
    int cols = count_bands(cp, w);
    box_list_free(&bl);
    free(ws);
    free(rp);
    free(cp);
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
        int y0 = r * h / rows;
        int y1 = (r + 1) * h / rows;
        for (int c = 0; c < cols; c++)
        {
            int x0 = c * w / cols;
            int x1 = (c + 1) * w / cols;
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

int split_letters(SDL_Surface *word_surface, struct box_list *out)
{
    return split_bands(word_surface, 0, out);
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
        free(rows);
    free(cols);
    free(kill_r);
    free(kill_c);
    return status;
    }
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
    for (int i = 0; i < count; i++)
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
        return -1;
    }
    int status = SDL_SaveBMP(letter, path);
    SDL_FreeSurface(letter);
    return status;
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
            if (save_letter(grid_surface, b, size, path) != 0)
            {
                return -1;
            }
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
        char extension[5] = ".bmp";
        for (size_t j = 0; j < letters.len; j++)
        {
            int n = snprintf(path, 512,
                             "%s/word_%02d_l%02d%s" , dir,
                             (int)i, (int)j, extension);
            if (n < 0 || n >= 512
                || save_letter(word, &letters.items[j], size, path) != 0)
            {
                free(letters.items);
                SDL_FreeSurface(word);
                return -1;
            }
        }
        free(letters.items);
        SDL_FreeSurface(word);
    }
    return 0;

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
        shift_box(out->cells.cells + i, out->grid.x, out->grid.y);
    }
    return LAYOUT_OK;
}

int build_words(SDL_Surface *bin, struct layout *out)
{
    SDL_Surface *l = crop(bin, &out->list);
    if (l == NULL)
    {
        return LAYOUT_ERR_WORDS;
    }
    int err = split_words(l, &out->words);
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
    return LAYOUT_OK;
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