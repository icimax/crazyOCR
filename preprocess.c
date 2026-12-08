#include "preprocess.h"
#include <math.h>
#include <err.h>
#include <stdlib.h>
#include <SDL_image.h>

double M_PI_ = 3.14159265358979323846;

SDL_Surface *load_sdl_image(const char *path)
{
    SDL_Surface *tmp = IMG_Load(path);
    if (tmp == NULL)
    {
        errx(1, "%s", IMG_GetError());
    }
    SDL_Surface *surf = SDL_ConvertSurfaceFormat(
        tmp, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(tmp);
    if (surf == NULL)
    {
        errx(1, "%s", SDL_GetError());
    }
    return surf;
}

void save_sdl_image(SDL_Surface *image, const char *path)
{
    if (SDL_SaveBMP(image, path)!= 0)
    {
        errx(1, "%s",SDL_GetError());
    }

}
Uint8 get_gray(SDL_Surface *surface, int x, int y)
{
    Uint8 r, g, b;
    SDL_GetRGB(get_pixel(surface, x, y), surface->format, &r, &g, &b);
    return r;
}

Uint32 get_pixel(SDL_Surface *surface, int x, int y)
{
    if (surface->format->BytesPerPixel != 4)
    {
        errx(1,"Wrong format of BytesPerPixel: 4 required");
    }
    if (x < 0 || y < 0 || x >= surface->w || y >= surface->h)
    {
        return 0;
    }
    Uint32 * pixels = (Uint32 *) (surface->pixels);
    Uint32 *p = pixels + y * surface->pitch/4 + x;
    return *p;
}

void set_pixel(SDL_Surface *surface, int x, int y, Uint32 pixel)
{
    if (surface->format->BytesPerPixel != 4)
    {
        errx(1, "Wrong format of BytesPerPixel: 4 required");
    }
    if (x < 0 || y < 0 || x >= surface->w || y >= surface->h)
    {
        return;
    }

    Uint32 *pixels = (Uint32 *)surface->pixels;
    pixels[y * (surface->pitch / 4) + x] = pixel;
}

void grayscale(SDL_Surface *surface)
{
    for (int x =0; x<surface->w;x++)
    {
        for  (int y =0; y<surface->h;y++)
        {
            Uint32 pixel = get_pixel(surface,x,y);
            Uint8 r,g,b;
            SDL_GetRGB(pixel,surface->format,&r,&g,&b);
            Uint8 gray_ver = 0.299 * r + 0.587 * g + 0.114 * b;
            Uint32 new_pixel =SDL_MapRGB(surface->format,gray_ver,
                gray_ver,gray_ver);
            set_pixel(surface, x, y, new_pixel);
        }

    }
}

void compute_histogram(SDL_Surface *surface, unsigned long hist[256])
{
    for (int i =0; i <256;i++)
    {
        hist[i] = 0;
    }
    for (int y = 0; y < surface->h; y++)
    {
        for (int x = 0; x < surface->w; x++)
        {
            hist[get_gray(surface, x, y)]++;
        }
    }
}

int otsu_method(SDL_Surface *surface, unsigned long hist[256])
{
    unsigned long tot = (unsigned long)surface->h * surface->w;
    double sum = 0;
    for (int i=0; i<256;i++)
    {
        sum+= (double)i * hist[i];
    }

    double sum_b = 0;
    unsigned long w_b =0;
    double best =0;
    int threshold =0;
    for (int i=0;i<256;i++)
    {
        w_b += hist[i];
        if (w_b ==0)
        {
            continue;
        }
        unsigned long w_f = tot - w_b;
        if (w_f == 0)
        {
            break;
        }
        sum_b += (double)i *hist[i];
        double diff = sum_b/w_b - (sum - sum_b)/w_f;
        double var = (double)w_b * w_f *diff *diff;
        if (var > best)
        {
            best = var;
            threshold = i+1;
        }
    }
    return threshold;
}
void stretch_contrast(SDL_Surface *s, int low_permille, int high_permille)
{
    unsigned long hist[256];
    compute_histogram(s, hist);
    unsigned long total = (unsigned long)s->w * (unsigned long)s->h;
    unsigned long low_cut = total * (unsigned long)low_permille / 1000;
    unsigned long high_cut = total * (unsigned long)high_permille / 1000;

    int lo = 0;
    unsigned long acc = 0;
    while (lo < 255 && acc + hist[lo] <= low_cut)
    {
        acc += hist[lo++];
    }
    int hi = 255;
    acc = 0;
    while (hi > 0 && acc + hist[hi] <= high_cut)
    {
        acc += hist[hi--];
    }
    if (hi - lo < 32)
    {
        return;
    }
    Uint8 lut[256];
    for (int i = 0; i < 256; i++)
    {
        int v = (i - lo) * 255 / (hi - lo);
        lut[i] = (Uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
    }
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            Uint8 g = lut[get_gray(s, x, y)];
            set_pixel(s, x, y, SDL_MapRGB(s->format, g, g, g));
        }
    }
}

int binarize_sauvola(SDL_Surface *s, int radius, double k)
{
    int w = s->w;
    int h = s->h;
    size_t stride = (size_t)w + 1;
    size_t n = stride * ((size_t)h + 1);
    Uint8 *gray = malloc((size_t)w * h);
    unsigned long long *sum = calloc(n, sizeof(*sum));
    unsigned long long *sq = calloc(n, sizeof(*sq));
    if (gray == NULL || sum == NULL || sq == NULL)
    {
        free(gray);
        free(sum);
        free(sq);
        return -1;
    }
    for (int y = 0; y < h; y++)
    {
        unsigned long long row = 0;
        unsigned long long row2 = 0;
        for (int x = 0; x < w; x++)
        {
            Uint8 g = get_gray(s, x, y);
            gray[(size_t)y * w + x] = g;
            row += g;
            row2 += (unsigned long long)g * g;
            sum[(size_t)(y + 1) * stride + x + 1] =
                sum[(size_t)y * stride + x + 1] + row;
            sq[(size_t)(y + 1) * stride + x + 1] =
                sq[(size_t)y * stride + x + 1] + row2;
        }
    }
    Uint32 black = SDL_MapRGB(s->format, 0, 0, 0);
    Uint32 white = SDL_MapRGB(s->format, 255, 255, 255);
    for (int y = 0; y < h; y++)
    {
        int y0 = y - radius < 0 ? 0 : y - radius;
        int y1 = y + radius + 1 > h ? h : y + radius + 1;
        for (int x = 0; x < w; x++)
        {
            int x0 = x - radius < 0 ? 0 : x - radius;
            int x1 = x + radius + 1 > w ? w : x + radius + 1;
            double area = (double)(x1 - x0) * (y1 - y0);
            double a = (double)(sum[y1 * stride + x1] - sum[y0 * stride + x1]
                - sum[y1 * stride + x0] + sum[y0 * stride + x0]);
            double b = (double)(sq[y1 * stride + x1] - sq[y0 * stride + x1]
                - sq[y1 * stride + x0] + sq[y0 * stride + x0]);
            double mean = a / area;
            double var = b / area - mean * mean;
            double sd = var > 0 ? sqrt(var) : 0;
            double t = mean * (1.0 + k * (sd / 128.0 - 1.0));
            set_pixel(s, x, y, gray[(size_t)y * w + x] <= t ? black : white);
        }
    }
    free(gray);
    free(sum);
    free(sq);
    return 0;
}


void black_or_white(SDL_Surface *surface, int threshold)
{
    for (int x =0; x<surface->w;x++)
    {
        for (int y =0; y<surface->h;y++)
        {
            Uint32 pixel = get_pixel(surface,x,y);
            Uint8 r,g,b;
            SDL_GetRGB(pixel,surface->format,&r,&g,&b);
            Uint8 gray = (r + g + b)/3;
            Uint32 new_pixel;
            if (gray < threshold)
            {
                new_pixel =SDL_MapRGB(surface->format,0,0,0);
            }
            else
            {
                new_pixel =SDL_MapRGB(surface->format,255,255,255);
            }
            set_pixel(surface, x, y, new_pixel);
        }

    }
}
int binarize(SDL_Surface *s, int local)
{
    if (s == NULL)
    {
        return -1;
    }
    grayscale(s);
    stretch_contrast(s, 2, 2);
    if (local)
    {
        int side = s->w < s->h ? s->w : s->h;
        int radius = side / 20 < 8 ? 8 : side / 20;
        return binarize_sauvola(s, radius, 0.3);
    }
    unsigned long hist[256];
    compute_histogram(s, hist);
    black_or_white(s, otsu_method(s, hist));
    return 0;
}

SDL_Surface *rotate(SDL_Surface *surface, double angle_deg, Uint8 fill)
{
    double angle_rad = M_PI_ * angle_deg /180;
    double c = cos(angle_rad);
    double s = sin(angle_rad);
    int w = surface->w;
    int h = surface->h;
    int new_w = (int) ceil(fabs(w * c) + fabs(h * s) - 1e-9);
    int new_h = (int) ceil(fabs(h * c) + fabs(w * s) - 1e-9);
    SDL_Surface *rot_surf = SDL_CreateRGBSurfaceWithFormat(0, new_w, new_h, 
    surface->format->BitsPerPixel, surface->format->format);
    if (rot_surf == NULL)
    {
        return NULL;
    }
    double src_cx = (w-1)/2.0;
    double src_cy = (h-1)/2.0;
    double dst_cx = (new_w - 1) / 2.0;
    double dst_cy = (new_h - 1) / 2.0;

    for (int y=0;y <new_h;y++)
    {
        for (int x=0;x<new_w;x++)
        {
            double dx = x -dst_cx;
            double dy = y - dst_cy;
            double sx = c * dx + s * dy + src_cx;
            double sy = -s * dx + c * dy + src_cy;
            Uint32 new_pixel;
            if (sy<0 || sx<0|| sy>h-1|| sx>w-1)
            {
                new_pixel =SDL_MapRGB(surface->format,fill,fill,fill);
            }
            else
            {
                int x0 = (int)floor(sx);
                int y0 = (int)floor(sy);
                int x1 = x0+1;
                if (x1 > w-1)
                {
                    x1 = w-1;
                }

                int y1 = y0+1;
                if (y1 > h-1)
                {
                    y1 = h-1;
                }
                double fx = sx - x0;
                double fy = sy - y0;
                double top_left = get_gray(surface, x0, y0);
                double bot_left = get_gray(surface, x0, y1);
                double top_right = get_gray(surface, x1, y0);
                double bot_right = get_gray(surface, x1, y1);
                double top = top_left * (1 - fx) + top_right * fx;
                double bot = bot_left * (1 - fx) + bot_right * fx;
                double value = top * (1 - fy) + bot * fy;
                value += 0.5;
                Uint8 val = (Uint8) value;
                new_pixel =SDL_MapRGB(surface->format,val,val,val);
            }
            set_pixel(rot_surf, x,y, new_pixel);
        }
    }
    return rot_surf;
}


int *label_components(SDL_Surface *surface, int *count)
{
    size_t n = (size_t)surface->w * (size_t)surface->h;
    int * labels = calloc(n, sizeof(int));
    if (labels == NULL)
    {
        return NULL;
    }
    int * stack = calloc(n, sizeof(int));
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

void invert_binary(SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            Uint8 g = 255 - get_gray(s, x, y);
            set_pixel(s, x, y, SDL_MapRGB(s->format, g, g, g));
        }
    }
}

int erase_small(SDL_Surface *s, int min_area)
{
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
    long *area = calloc((size_t)count + 1, sizeof(long));
    if (area == NULL)
    {
        free(labels);
        return -1;
    }
    size_t total = (size_t)s->w * (size_t)s->h;
    for (size_t i = 0; i < total; i++)
    {
        area[labels[i]]++;
    }
    Uint32 white = SDL_MapRGB(s->format, 255, 255, 255);
    for (int y = 0; y < s->h; y++)
    {
        for (int x = 0; x < s->w; x++)
        {
            int l = labels[(size_t)y * s->w + x];
            if (l > 0 && area[l] < min_area)
            {
                set_pixel(s, x, y, white);
            }
        }
    }
    free(area);
    free(labels);
    return 0;
}
int remove_small_components(SDL_Surface *s, int min_area, int invert)
{
    if (s == NULL || min_area < 1 || s->format->BytesPerPixel != 4)
    {
        return -1;
    }
    if (!invert)
    {
        return erase_small(s, min_area);
    }
    invert_binary(s);
    int err = erase_small(s, min_area);
    invert_binary(s);
    return err;
}

