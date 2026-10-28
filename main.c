#include <err.h>
#include "decoupage.h"

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        errx(1, "usage: %s input output angle", argv[0]);
    }

    SDL_Surface *s = load_image(argv[1]);
    grayscale(s);

    unsigned long hist[256];
    compute_histogram(s, hist);
    black_or_white(s, otsu_method(s, hist));

    SDL_Surface *r = rotate(s, atof(argv[3]), 255);
    if (r == NULL)
    {
        errx(1, "rotate failed");
    }
    save_image(r, argv[2]);

    SDL_FreeSurface(s);
    SDL_FreeSurface(r);
    return 0;
}
