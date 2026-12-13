/* gen_letters_bmp.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define IMG_W 28
#define IMG_H 28
#define IMG_PIXELS (IMG_W * IMG_H)

/* Police 5x7 : 1 = trait, 0 = fond */
static const unsigned char FONT_5X7[26][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* A */
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}, /* B */
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C */
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}, /* D */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}, /* F */
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, /* G */
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* H */
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* I */
    {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C}, /* J */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, /* K */
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, /* L */
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M */
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}, /* N */
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O */
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, /* P */
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, /* Q */
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R */
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, /* S */
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* T */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, /* V */
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, /* W */
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, /* X */
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, /* Y */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}  /* Z */
};

static void write_u16_le(FILE *f, unsigned short v) {
    unsigned char b[2] = {(unsigned char)(v & 0xFFu),
                          (unsigned char)((v >> 8) & 0xFFu)};
    fwrite(b, 1, 2, f);
}

static void write_u32_le(FILE *f, unsigned int v) {
    unsigned char b[4] = {
        (unsigned char)(v & 0xFFu), (unsigned char)((v >> 8) & 0xFFu),
        (unsigned char)((v >> 16) & 0xFFu), (unsigned char)((v >> 24) & 0xFFu)};
    fwrite(b, 1, 4, f);
}

static void paint_brush_3x3(unsigned char canvas[IMG_PIXELS], int cx, int cy) {
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int x = cx + dx;
            int y = cy + dy;
            if (x >= 0 && x < IMG_W && y >= 0 && y < IMG_H) {
                canvas[y * IMG_W + x] = 0;
            }
        }
    }
}

/* Rendu 28x28 : fond blanc (255), lettre en noir (0) avec epaisseur lisible */
static void render_letter_28x28(int class_idx, unsigned char out[IMG_PIXELS]) {
    const int margin = 4;
    const int box_w = IMG_W - 2 * margin; /* 20 px */
    const int box_h = IMG_H - 2 * margin; /* 20 px */

    memset(out, 255, IMG_PIXELS);

    for (int gy = 0; gy < 7; gy++) {
        for (int gx = 0; gx < 5; gx++) {
            int bit = (FONT_5X7[class_idx][gy] >> (4 - gx)) & 1;
            if (bit) {
                int cx = margin + (gx * (box_w - 1)) / 4;
                int cy = margin + (gy * (box_h - 1)) / 6;
                paint_brush_3x3(out, cx, cy);
            }
        }
    }
}

static int save_bmp_28x28(const char *path,
                          const unsigned char pixels[IMG_PIXELS]) {
    FILE *f = fopen(path, "wb");
    if (!f)
        return 0;

    const unsigned int palette_bytes = 256u * 4u;
    const unsigned int header_bytes = 14u + 40u;
    const unsigned int pixel_offset = header_bytes + palette_bytes;
    const unsigned int file_size = pixel_offset + IMG_PIXELS;

    /* BITMAPFILEHEADER (14 octets) */
    fwrite("BM", 1, 2, f);
    write_u32_le(f, file_size);
    write_u16_le(f, 0);
    write_u16_le(f, 0);
    write_u32_le(f, pixel_offset);

    /* BITMAPINFOHEADER (40 octets) */
    write_u32_le(f, 40u);
    write_u32_le(f, IMG_W);
    write_u32_le(f, IMG_H);
    write_u16_le(f, 1u);
    write_u16_le(f, 8u);
    write_u32_le(f, 0u);
    write_u32_le(f, IMG_PIXELS);
    write_u32_le(f, 2835u);
    write_u32_le(f, 2835u);
    write_u32_le(f, 256u);
    write_u32_le(f, 256u);

    /* Palette niveaux de gris (256 x RGBA) */
    for (int i = 0; i < 256; i++) {
        unsigned char rgba[4] = {(unsigned char)i, (unsigned char)i,
                                 (unsigned char)i, 0};
        fwrite(rgba, 1, 4, f);
    }

    /* Lignes stockees de bas en haut dans un BMP bottom-up */
    for (int y = IMG_H - 1; y >= 0; y--) {
        fwrite(&pixels[y * IMG_W], 1, IMG_W, f);
    }

    fclose(f);
    return 1;
}

int main(int argc, char **argv) {
    const char *out_dir = (argc >= 2) ? argv[1] : "data/tmp_letters";
    if (mkdir(out_dir, 0775) != 0) {
        /* Ignore l'erreur si le dossier existe deja */
    }

    unsigned char img[IMG_PIXELS];
    char filepath[512];

    for (int i = 0; i < 26; i++) {
        char letter = (char)('A' + i);
        render_letter_28x28(i, img);
        snprintf(filepath, sizeof(filepath), "%s/%c.bmp", out_dir, letter);
        if (!save_bmp_28x28(filepath, img)) {
            fprintf(stderr, "Erreur ecriture BMP : %s\n", filepath);
            return 1;
        }
    }

    printf("26 images BMP 28x28 (A.bmp..Z.bmp) ecrites dans '%s'\n", out_dir);
    return 0;
}