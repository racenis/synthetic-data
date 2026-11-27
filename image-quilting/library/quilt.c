#include "quilt.h"

#include "patch.h"

void quilt_quilt(quilt_image_t* source, quilt_image_t* image) {
	for (int y = 0; y < image->height; y += 16)
	for (int x = 0; x < image->width; x += 16) {
		quilt_patch_t patch;
		
		int flags = 0;
		if (x != 0) flags |= PATCH_USE_LEFT;
		if (y != 0) flags |= PATCH_USE_TOP;
		
		// for tiling textures
		if (x + 16 >= image->width) flags |= PATCH_USE_RIGHT;
		if (y + 16 >= image->height) flags |= PATCH_USE_BOTTOM;
		
		quilt_patch_pick(source, image, &patch, 16, 16, x, y, flags);
		
		quilt_patch_quilt(source, image, &patch, x, y, flags);
		
		// for tiling textures
		quilt_patch_t copy;
			
		copy.width = patch.width;
		copy.height = patch.height;
		
		copy.x = x;
		copy.y = y;
		
		if (x == 0) {
			quilt_patch_copy(image, image, &copy, image->width, y, 0);
		}
		
		if (y == 0) {
			quilt_patch_copy(image, image, &copy, x, image->height, 0);
		}
		
		if (x == 0 && y == 0) {
			quilt_patch_copy(image, image, &copy, image->width, image->height, 0);
		}
		
		if (x + 16 >= image->width) {
			copy.x = image->width;
			copy.y = y;
			
			quilt_patch_copy(image, image, &copy, 0, y, 0);
		}
		
		if (x + 16 >= image->height) {
			copy.x = x;
			copy.y = image->height;
			
			quilt_patch_copy(image, image, &copy, x, 0, 0);
		}
		
		if (x + 16 >= image->width && x + 16 >= image->height) {
			copy.x = image->width;
			copy.y = image->height;
			
			quilt_patch_copy(image, image, &copy, 0, 0, 0);
		}
	}
}