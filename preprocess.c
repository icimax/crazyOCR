#include "preprocess.h"
#include <math.h>
#include <err.h>

double M_PI_ = 3.14159265358979323846;

SDL_Surface *load_sdl_image(const char *path)
{
    SDL_Surface *tmp = SDL_LoadBMP(path);
    if (tmp == NULL)
    {
        errx(1, "%s", SDL_GetError());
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
    unsigned long tot = surface->h * surface->w;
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

