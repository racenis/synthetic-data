#ifndef PATCH_H
#define PATCH_H

#include "image.h"

typedef struct {
	int width;
	int height;
	
	int x;
	int y;
	
	quilt_image_t* source;
} quilt_patch_t;

void quilt_patch_from_coords(quilt_image_t* source, quilt_patch_t* patch, int w, int h, int x, int y);
void quilt_patch_pick(quilt_image_t* source, quilt_image_t* image, quilt_patch_t* patch, int w, int h, int x, int y, int flags);

// NOTE: i just realized that we have the source inside the patch... which means
// that we don't actually need to pass it in?? into the function??
// TODO: fix i guess
void quilt_patch_copy(quilt_image_t* source, quilt_image_t* image, quilt_patch_t* patch, int x, int y, int flags);
void quilt_patch_quilt(quilt_image_t* source, quilt_image_t* image, quilt_patch_t* patch, int x, int y, int flags);

void quilt_patch_merge(quilt_image_t* image, quilt_patch_t* a, quilt_patch_t* b, int x, int y, int flags);

enum {
	PATCH_USE_TOP = 1,
	PATCH_USE_RIGHT = 2,
	PATCH_USE_BOTTOM = 4,
	PATCH_USE_LEFT = 8,
	
	// maybe mirror left-to-right and mirror top-to-bottom?
	
	PATCH_BEGIN_TOP_LEFT = 16,
	PATCH_BEGIN_TOP_RIGHT = 32,
	PATCH_BEGIN_BOTTOM_LEFT = 64,
	PATCH_BEGIN_BOTTOM_RIGHT = 128,
};

#endif // PATCH_H