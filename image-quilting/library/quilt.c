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
		
		// TODO: fix this
		/*if (x == 0 && y == 0) {
			patch.x = 33;
			patch.y = 198;
		}*/
		
		// for tiling textures
		quilt_patch_t copy;
			
		copy.width = patch.width;
		copy.height = patch.height;
		
		copy.x = x;
		copy.y = y;
		
		if (x + 16 >= image->width) {
			copy.x = 0;
			copy.y = y;
			
			quilt_patch_copy(image, image, &copy, image->width, y, 0);
		}
		
		if (y + 16 >= image->height) {
			copy.x = x;
			copy.y = 0;
			
			quilt_patch_copy(image, image, &copy, x, image->height, 0);
		}
		
		if (x + 16 >= image->width && y + 16 >= image->height) {
			copy.x = 0;
			copy.y = 0;
			
			quilt_patch_copy(image, image, &copy, image->width, image->height, 0);
		}
		
		quilt_patch_quilt(source, image, &patch, x, y, flags);
		
		if (x + 16 >= image->width) {
			copy.x = image->width;
			copy.y = y;
			
			quilt_patch_copy(image, image, &copy, 0, y, 0);
		}
		
		if (y + 16 >= image->height) {
			copy.x = x;
			copy.y = image->height;
			
			quilt_patch_copy(image, image, &copy, x, 0, 0);
		}
		
		if (x + 16 >= image->width && y + 16 >= image->height) {
			copy.x = image->width;
			copy.y = image->height;
			
			quilt_patch_copy(image, image, &copy, 0, 0, 0);
		}
	}
}

void quilt_edges(quilt_image_t* source, quilt_image_t* edges, quilt_image_t* image, int t, int b, int l, int r) {
	quilt_image_t top;
	quilt_image_t bottom;
	quilt_image_t left;
	quilt_image_t right;
	
	quilt_image_copy(edges, &top, t);
	quilt_image_copy(edges, &bottom, b);
	quilt_image_copy(edges, &left, l);
	quilt_image_copy(edges, &right, r);
	
	// copy in the border (without corners)
	quilt_patch_t patch;
	
	patch.width = 16;
	patch.height = 16;
	
	patch.source = &top;
	for (int x = 16; x < image->width - 16; x += 16) {
		patch.x = x;
		patch.y = 0;
		
		quilt_patch_copy(&top, image, &patch, patch.x, patch.y, 0);
	}
	
	patch.source = &bottom;
	for (int x = 16; x < image->width - 16; x += 16) {
		patch.x = x;
		patch.y = image->height - 16;
		
		quilt_patch_copy(&bottom, image, &patch, patch.x, patch.y, 0);
	}
	
	patch.source = &left;
	for (int y = 16; y < image->height - 16; y += 16) {
		patch.x = 0;
		patch.y = y;
		
		quilt_patch_copy(&left, image, &patch, patch.x, patch.y, 0);
	}
	
	patch.source = &right;
	for (int y = 16; y < image->height - 16; y += 16) {
		patch.x = image->width - 16;
		patch.y = y;
		
		quilt_patch_copy(&right, image, &patch, patch.x, patch.y, 0);
	}
	
	// patch in the corners
	quilt_patch_t p;
	quilt_patch_t q;
	
	p.width = q.width = 16;
	p.height = q.height = 16;
	
	p.x = q.x = 0;
	p.y = q.y = 0;
	
	p.source = &top;
	q.source = &left;
	
	quilt_patch_merge(image, &p, &q, p.x, p.y, PATCH_BEGIN_TOP_LEFT);
	
	
	p.x = q.x = image->width - 16;
	p.y = q.y = 0;
	
	p.source = &top;
	q.source = &right;
	
	quilt_patch_merge(image, &p, &q, p.x, p.y, PATCH_BEGIN_TOP_RIGHT);
	
	
	p.x = q.x = 0;
	p.y = q.y = image->height - 16;
	
	p.source = &bottom;
	q.source = &left;
	
	quilt_patch_merge(image, &p, &q, p.x, p.y, PATCH_BEGIN_BOTTOM_LEFT);
	
	
	p.x = q.x = image->width - 16;
	p.y = q.y = image->height - 16;
	
	p.source = &bottom;
	q.source = &right;
	
	quilt_patch_merge(image, &p, &q, p.x, p.y, PATCH_BEGIN_BOTTOM_RIGHT);
	
	// fill in the middle
	for (int y = 16; y < image->height - 16; y += 16)
	for (int x = 16; x < image->width - 16; x += 16) {
		quilt_patch_t patch;
		
		int flags = PATCH_USE_LEFT | PATCH_USE_TOP;

		if (x + 32 >= image->width) flags |= PATCH_USE_RIGHT;
		if (y + 32 >= image->height) flags |= PATCH_USE_BOTTOM;
		
		quilt_patch_pick(source, image, &patch, 16, 16, x, y, flags);
		quilt_patch_quilt(source, image, &patch, x, y, flags);
	}
	
	
	quilt_image_clear(&top);
	quilt_image_clear(&bottom);
	quilt_image_clear(&left);
	quilt_image_clear(&right);
}