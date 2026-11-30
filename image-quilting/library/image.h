#ifndef IMAGE_H
#define IMAGE_H

typedef struct {
	int width;
	int height;
	
	int* r;
	int* g;
	int* b;
} quilt_image_t;

enum {
	QUILT_ROTATE_90 = 1,
	QUILT_ROTATE_180 = 2,
	QUILT_ROTATE_270 = 4,
	QUILT_ROTATE_FLIP_VERTICAL = 8,
	QUILT_ROTATE_FLIP_HORIZONTAL = 16,
};

void quilt_image_from_pixels(quilt_image_t* image, const unsigned char* pixels, int width, int height);
void quilt_image_copy(quilt_image_t* source, quilt_image_t* dest, int flags);
void quilt_image_init(quilt_image_t* image, int width, int height, int r, int g, int b);

void quilt_image_clear(quilt_image_t* image);

void quilt_image_to_pixels(quilt_image_t* image, unsigned char* pixels);
void quilt_image_to_pixels_border(quilt_image_t* image, unsigned char* pixels);

int quilt_image_sample_r(quilt_image_t* image, int x, int y);
int quilt_image_sample_g(quilt_image_t* image, int x, int y);
int quilt_image_sample_b(quilt_image_t* image, int x, int y);

void quilt_image_write_r(quilt_image_t* image, int x, int y, int value);
void quilt_image_write_g(quilt_image_t* image, int x, int y, int value);
void quilt_image_write_b(quilt_image_t* image, int x, int y, int value);

#endif // IMAGE_H