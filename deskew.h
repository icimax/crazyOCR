#ifndef DESKEW_H
#define DESKEW_H

#include <SDL2/SDL.h>

SDL_Surface *deskew_apply(SDL_Surface *input, double *correction);

#endif
