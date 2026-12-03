#include "pipeline.h"
#include "preprocess.h"
#include <gio/gio.h>
#include <stdlib.h>
#include <errno.h>
#include <glib/gstdio.h>
#include "deskew.h"

static gboolean fail(GError **error, const char *message)
{
	g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, message);
	return FALSE;
}

static SDL_Surface *to_surface(GdkPixbuf *image, GError **error)
{
	if (!GDK_IS_PIXBUF(image)){
		fail(error, "A valid image is required.");
		return NULL;
	}
	int width = gdk_pixbuf_get_width(image);
	int height = gdk_pixbuf_get_height(image);
	if ((guint64)width * height > 16000000) {
		fail(error, "Image exceeds the 16-million-pixel processing limit.");
		return NULL;
	}
	SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
			0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!surface) {
		fail(error, SDL_GetError());
		return NULL;
	}
	int stride = gdk_pixbuf_get_rowstride(image);
	int channels = gdk_pixbuf_get_n_channels(image);
	const guchar *pixels = gdk_pixbuf_read_pixels(image);
	for (int y = 0; y < height; y++) {
		const guchar *row = pixels + (gsize)y * stride;
		for (int x = 0; x < width; x++) {
			const guchar *pixel = row + x * channels;
			unsigned int alpha = 255;
			if (channels == 4)
				alpha = pixel[3];
			Uint8 r = (pixel[0] * alpha + 255 * (255 - alpha)) / 255;
			Uint8 g = (pixel[1] * alpha + 255 * (255 - alpha)) / 255;
			Uint8 b = (pixel[2] * alpha + 255 * (255 - alpha)) / 255;
			set_pixel(surface, x, y, SDL_MapRGB(surface->format, r, g, b));
		}
	}
	return surface;
}

/* Convert a grayscale surface into an independently owned RGB preview. */
static GdkPixbuf *surface_preview(SDL_Surface *surface){
    if (!surface)
        return NULL;

    GdkPixbuf *image = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8,
            surface->w, surface->h);

    if (!image)
        return NULL;

    int stride = gdk_pixbuf_get_rowstride(image);
    guchar *pixels = gdk_pixbuf_get_pixels(image);
    for (int y = 0; y < surface->h; y++) {
        guchar *row = pixels + (gsize)y * stride;
        for (int x = 0; x < surface->w; x++) {
            Uint8 value = get_gray(surface, x, y);
            row[3 * x] = value;
            row[3 * x + 1] = value;
            row[3 * x + 2] = value;
        }
    }
    return image;
}

/** Deskew independently of segmentation; preserve input on every failure. */
GdkPixbuf *ocr_pipeline_rotate(GdkPixbuf *image, double *correction,
        GError **error){
    SDL_Surface *source = to_surface(image, error);
    if (!source)
        return NULL;

    SDL_Surface *straight = deskew_apply(source, correction);
    SDL_FreeSurface(source);
    if (!straight){
        fail(error, SDL_GetError());
        return NULL;
    }

    GdkPixbuf *preview = surface_preview(straight);
    SDL_FreeSurface(straight);
    if (!preview)
        fail(error, "Cannot allocate rotated preview.");
    return preview;
}

gboolean ocr_pipeline_build(GdkPixbuf *image, OcrPipeline *out,
		GError **error)
{
	SDL_Surface *source = to_surface(image, error);
	if (!source)
		return FALSE;

	double correction;
	out->binary = deskew_apply(source, &correction);
	SDL_FreeSurface(source);

	if (!out->binary)
		return fail(error, SDL_GetError());

	unsigned long histogram[256];
	compute_histogram(out->binary, histogram);
	int threshold = otsu_method(out->binary, histogram);
	black_or_white(out->binary, threshold);
	int count = 0;
	int *labels = label_components(out->binary, &count);
	if (!labels || count == 0) {
		free(labels);
		return fail(error, "Preprocessed image has no detected components.");
	}
	struct box grid_box = {0};
	struct box words_box = {0};
	int grid_status = find_grid(out->binary, &grid_box, labels, count);
	int words_status = -1;
	if (grid_status == 0)
		words_status = find_word_list(out->binary, &grid_box,
				&words_box, labels, count);
	free(labels);
	if (grid_status != 0)
		return fail(error, "Preprocessed image: grid region not detected.");

	out->grid = crop(out->binary, &grid_box);
	if (!out->grid || find_cells(out->grid, &out->cells) != 0)
		return fail(error, "Preprocessed image: grid cells not detected.");
	out->grid_found = TRUE;
	if (words_status != 0)
		return fail(error, "Grid detected, but word-list region not found.");
	out->word_list = crop(out->binary, &words_box);
	if (!out->word_list || split_words(out->word_list, &out->words) != 0)
		return fail(error, "Grid detected, but words could not be segmented.");
	out->words_found = TRUE;
	return TRUE;
}

/* Return an owned preview of the current pipeline image. */
GdkPixbuf *ocr_pipeline_preview(const OcrPipeline *pipeline)
{
    return surface_preview(pipeline->binary);
}

void ocr_pipeline_clear(OcrPipeline *pipeline)
{
	SDL_FreeSurface(pipeline->binary);
	SDL_FreeSurface(pipeline->grid);
	SDL_FreeSurface(pipeline->word_list);
	grid_cells_free(&pipeline->cells);
	box_list_free(&pipeline->words);
	*pipeline = (OcrPipeline){0};
}

#define LETTER_IMAGE_SIZE 28

gboolean ocr_pipeline_save_letters(const OcrPipeline *pipeline,
		char **directory, GError **error)
{
	*directory = NULL;
	if (!pipeline->grid_found || !pipeline->words_found)
		return fail(error, "Detect grid cells and words before splitting.");

	char *cwd = g_get_current_dir();
	char *root = g_build_filename(cwd, "output", NULL);
	g_free(cwd);
	if (g_mkdir_with_parents(root, 0755) != 0) {
		int code = errno;
		g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(code),
				"Cannot create %s: %s", root, g_strerror(code));
		g_free(root);
		return FALSE;
	}
	char *path = g_build_filename(root, "letters-XXXXXX", NULL);
	g_free(root);
	if (!g_mkdtemp(path)) {
		int code = errno;
		g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(code),
				"Cannot create letter directory: %s", g_strerror(code));
		g_free(path);
		return FALSE;
	}
	*directory = path;
	SDL_ClearError();
	if (save_letters(path, pipeline->grid, &pipeline->cells,
				pipeline->word_list, &pipeline->words,
				LETTER_IMAGE_SIZE) != 0) {
		const char *detail = SDL_GetError();
		if (!detail || !*detail)
			detail = "Letter extraction or splitting failed";
		g_set_error(error, G_IO_ERROR, G_IO_ERROR_FAILED,
				"%s. Partial output may remain in %s", detail, path);
		return FALSE;
	}
	return TRUE;
}
