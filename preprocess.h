#ifndef PREPROCESS_H
#define PREPROCESS_H

#include <SDL2/SDL.h>


SDL_Surface *load_sdl_image(const char *path);
void save_sdl_image(SDL_Surface *image, const char *path);
Uint8 get_gray(SDL_Surface *surface, int x, int y);
Uint32 get_pixel(SDL_Surface *surface, int x, int y);
void set_pixel(SDL_Surface *surface, int x, int y, Uint32 pixel);
void grayscale(SDL_Surface *surface);
void compute_histogram(SDL_Surface *surface, unsigned long hist[256]);
int *label_components(SDL_Surface *surface, int *count);
void stretch_contrast(SDL_Surface *s, int low_permille, int high_permille);
int binarize_sauvola(SDL_Surface *s, int radius, double k);
int binarize(SDL_Surface *s, int local);
int otsu_method(SDL_Surface *surface, unsigned long hist[256]);
void black_or_white(SDL_Surface *surface, int threshold);
SDL_Surface *rotate(SDL_Surface *surface, double angle_deg, Uint8 fill);
int remove_small_components(SDL_Surface *s, int min_area, int invert);
int auto_min_area(SDL_Surface *s);

#endif
