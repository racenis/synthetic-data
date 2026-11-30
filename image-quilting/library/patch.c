#include "patch.h"

#include <string.h>
#include <stdlib.h>

#define CANDIDATE_COUNT 8

#include <stdio.h>

void quilt_patch_from_coords(quilt_image_t* source, quilt_patch_t* patch, int w, int h, int x, int y) {
	memset(patch, 0, sizeof(quilt_patch_t));
	
	patch->width = w;
	patch->height = h;
	
	patch->x = x;
	patch->y = y;
	
	patch->source = source;
}

void quilt_patch_pick(quilt_image_t* source, quilt_image_t* image, quilt_patch_t* patch, int w, int h, int x, int y, int flags) {
	// the original image quilting paper suggests using a 1/6 size border
	const int border_w = w / 6 + 1;
	const int border_h = h / 6 + 1;
	
	// TODO: if not PATCH_USE_XYZ is set, maybe choose a patch at random?
	/*if (!(flags & (PATCH_USE_TOP | PATCH_USE_BOTTOM | PATCH_USE_LEFT | PATCH_USE_RIGHT))) {
		quilt_patch_from_coords(source, patch, w, h, 32, 32);
	}*/
	
	// to make similarity comparison simpler, we'll first generate a mask to
	// determine which pixels in the patch should contribute to the similarity
	int mask_w = border_w + border_w + w;
	int mask_h = border_h + border_h + h;
	
	int mask_size = mask_w * mask_h;
	char* mask = malloc(mask_size);
	memset(mask, 0, mask_size);
	
	// first we'll initialize all of the pixels of the mask, while skipping over
	// the borders that we won't need to compare
	int x_start = flags & PATCH_USE_LEFT ? 0 : border_w;
	int x_end = flags & PATCH_USE_RIGHT ? mask_w : mask_w - border_w;
	
	int y_start = flags & PATCH_USE_TOP ? 0 : border_h;
	int y_end = flags & PATCH_USE_BOTTOM ? mask_h : mask_h - border_h;

	for (int y = y_start; y < y_end; y++)
	for (int x = x_start; x < x_end; x++) {
		const int offset = y * mask_w + x;
		mask[offset] = 1;
	}
	
	// then we cut out the middle of the patch, keeping only the borders
	for (int y = border_h; y < mask_h - border_h; y++)
	for (int x = border_w; x < mask_w - border_w; x++) {
		const int offset = y * mask_w + x;
		mask[offset] = 0;
	}
	
	// now we can iterate over the various candidate patches and find the best
	// candidates for the patch in the image
	int worst_score = INT_MAX;
	int worst_index = 0;
	int candidates_scores[CANDIDATE_COUNT];
	int candidates_x[CANDIDATE_COUNT];
	int candidates_y[CANDIDATE_COUNT];
	for (int i = 0; i < CANDIDATE_COUNT; i++) {
		candidates_scores[i] = INT_MAX;
		candidates_x[i] = 0;
		candidates_y[i] = 0;
	}
	
	// commenting out the original patch candidate selection logic for now
	// TODO: figure out what's the best way to do this ??
	//for (int candidate_y = 0; candidate_y < source->height; candidate_y += h)
	//for (int candidate_x = 0; candidate_x < source->width; candidate_x += w) {
	for (int candidate_y = h; candidate_y < source->height - h; candidate_y += h)
	for (int candidate_x = w; candidate_x < source->width - w; candidate_x += w) {
		const int source_x = candidate_x - border_w;
		const int source_y = candidate_y - border_h;
		const int image_x = x - border_w;
		const int image_y = y - border_h;
		
		int this_score = 0;
		
		for (int y = 0; y < mask_h; y++)
		for (int x = 0; x < mask_w; x++) {
			const int offset = y * mask_w + x;
			if (!mask[offset]) continue;
			
			const int s_r = quilt_image_sample_r(source, source_x + x, source_y + y);
			const int s_g = quilt_image_sample_g(source, source_x + x, source_y + y);
			const int s_b = quilt_image_sample_b(source, source_x + x, source_y + y);
			
			const int i_r = quilt_image_sample_r(image, image_x + x, image_y + y);
			const int i_g = quilt_image_sample_g(image, image_x + x, image_y + y);
			const int i_b = quilt_image_sample_b(image, image_x + x, image_y + y);
			
			this_score += (s_r - i_r) * (s_r - i_r);
			this_score += (s_g - i_g) * (s_g - i_g);
			this_score += (s_b - i_b) * (s_b - i_b);
			
			if (this_score > worst_score) goto give_up_on_this_candidate;
		}
	give_up_on_this_candidate:
		
		if (this_score > worst_score) continue;
		
		candidates_scores[worst_index] = this_score;
		candidates_x[worst_index] = candidate_x;
		candidates_y[worst_index] = candidate_y;
		
		worst_score = 0;
		for (int i = 0; i < CANDIDATE_COUNT; i++) {
			if (candidates_scores[i] < worst_score) continue;
			worst_score = candidates_scores[i];
			worst_index = i;
		}
	}
	
	free(mask);
	mask = NULL;
	
	// for now we'll just use a hash instead of an actual random function for
	// reproducibility during debugging
	static unsigned long hash = 5381;
	hash = ((hash << 5) + hash) + worst_score;
	
	const int selected_candidate = hash % CANDIDATE_COUNT;
	
	const int select_x = candidates_x[selected_candidate];
	const int select_y = candidates_y[selected_candidate];
	
	// okay, we're done here ;33
	quilt_patch_from_coords(source, patch, w, h, select_x, select_y);
}

void quilt_patch_copy(quilt_image_t* source, quilt_image_t* image, quilt_patch_t* patch, int im_x, int im_y, int flags) {
	for (int py = 0; py < 16; py++)
		for (int px = 0; px < 16; px++) {
			const int r = quilt_image_sample_r(source, patch->x + px, patch->y + py);
			const int g = quilt_image_sample_g(source, patch->x + px, patch->y + py);
			const int b = quilt_image_sample_b(source, patch->x + px, patch->y + py);

			quilt_image_write_r(image, im_x + px, im_y + py, r);
			quilt_image_write_g(image, im_x + px, im_y + py, g);
			quilt_image_write_b(image, im_x + px, im_y + py, b);
		}
}

void quilt_patch_quilt(quilt_image_t* source, quilt_image_t* image, quilt_patch_t* patch, int im_x, int im_y, int flags) {
	// the original image quilting paper suggests using a 1/6 size border
	const int border_w = patch->width / 6 + 1;
	const int border_h = patch->height / 6 + 1;
	
	int mask_w = border_w + border_w + patch->width;
	int mask_h = border_h + border_h + patch->height;
	
	int mask_size = mask_w * mask_h;
	
	// here we'll use three different masks
	
	// the copy mask will be used to determine which pixels from our current
	// patch will be copied into the final image at the end
	char* copy_mask = malloc(mask_size);
	memset(copy_mask, 0, mask_size);
	
	// the cut mask will be used to determine which pixels we are allowed to cut
	// for each side
	char* cut_mask = malloc(mask_size);
	memset(cut_mask, 0, mask_size);
	
	// the cut path will be used to find the path in the cut mask for the cut
	int* cut_path = malloc(mask_size * sizeof(int));
	memset(cut_path, 0xFF, mask_size * sizeof(int));
	char* cut_started = malloc(mask_size);
	memset(cut_started, 0, mask_size);
	
	
	
	
	// next we'll initialize the copy mask. we'll always copy the middle of the
	// patch, but we'll use the cut logic to determine whether the borders need
	// to be copied
	int x_start = flags & PATCH_USE_LEFT ? 0 : border_w;
	int x_end = flags & PATCH_USE_RIGHT ? mask_w : mask_w - border_w;
	
	int y_start = flags & PATCH_USE_TOP ? 0 : border_h;
	int y_end = flags & PATCH_USE_BOTTOM ? mask_h : mask_h - border_h;

	// TODO: if using push left ... etc, we need to push them!!
	
	for (int y = y_start; y < y_end; y++)
	for (int x = x_start; x < x_end; x++) {
		const int offset = y * mask_w + x;
		copy_mask[offset] = 1;
	}
	
	
	
	
	// first we'll do a horizontal cut, so we need to initialize the cut mask,
	// and after that we can start computing the optimal cut
	if (flags & PATCH_USE_TOP) {
		int y_from = 0;
		int y_to = border_h;
		
		// TODO: do push if needed
		
		for (int y = y_from; y < y_to; y++)
		for (int x = 0; x < mask_w; x++) {
			const int offset = y * mask_w + x;
			cut_mask[offset] = 1;
		}
	}
	
	if (flags & PATCH_USE_BOTTOM) {
		int y_from = mask_h - border_h;
		int y_to = mask_h;
		
		// TODO: do push if needed
		
		for (int y = y_from; y < y_to; y++)
		for (int x = 0; x < mask_w; x++) {
			const int offset = y * mask_w + x;
			cut_mask[offset] = 1;
		}
	}
	
	// now we can compute the optimal cut path
	for (int x = 0; x < mask_w; x++)
	for (int y = 0; y < mask_h; y++) {
		const int offset = y * mask_w + x;
		if (!cut_mask[offset]) continue;
		
		const int source_x = patch->x - border_w;
		const int source_y = patch->y - border_h;
		const int image_x = im_x - border_w;
		const int image_y = im_y - border_h;
		
		const int s_r = quilt_image_sample_r(source, source_x + x, source_y + y);
		const int s_g = quilt_image_sample_g(source, source_x + x, source_y + y);
		const int s_b = quilt_image_sample_b(source, source_x + x, source_y + y);
		
		const int i_r = quilt_image_sample_r(image, image_x + x, image_y + y);
		const int i_g = quilt_image_sample_g(image, image_x + x, image_y + y);
		const int i_b = quilt_image_sample_b(image, image_x + x, image_y + y);
		
		int this_score = 0;
		this_score += (s_r - i_r) * (s_r - i_r);
		this_score += (s_g - i_g) * (s_g - i_g);
		this_score += (s_b - i_b) * (s_b - i_b);
		
		if (!cut_started[y]) {
			cut_path[offset] = this_score;
			
			cut_started[y] = 1;
			continue;
		}
		
		int best_score = INT_MAX;
		
		const int top_offset = (y - 1) * mask_w + x - 1;
		const int mid_offset = y * mask_w + x - 1;
		const int btm_offset = (y + 1) * mask_w + x - 1;
		
		if (y > 0 && cut_mask[top_offset] && cut_path[top_offset] >= 0 && cut_path[top_offset] < best_score) {
			best_score = cut_path[top_offset];
		}
		
		if (cut_mask[mid_offset] && cut_path[mid_offset] >= 0 && cut_path[mid_offset] < best_score) {
			best_score = cut_path[mid_offset];
		}
		
		if (y < mask_h - 1 && cut_mask[btm_offset] && cut_path[btm_offset] >= 0 && cut_path[btm_offset] < best_score) {
			best_score = cut_path[btm_offset];
		}
		
		if (best_score == INT_MAX) {
			cut_path[offset] = INT_MAX;
		} else {
			cut_path[offset] = best_score + this_score;
		}
	}
	
	// and finally we can write the cut to the copy buffer
	int last_top = -1;
	int last_btm = -1;
	for (int x = mask_w - 1; x >= 0; x--) {
		int this_top = -1;
		int this_btm = -1;
		
		// find the cut for the top of the patch
		if (last_top < 0) {
			for (int y = 0; y < mask_h/2; y++) {
				const int offset = y * mask_w + x;
				if (!cut_mask[offset]) continue;
				
				if (this_top < 0) {
					this_top = y;
					continue;
				}
				
				const int offset_prev = this_top * mask_w + x;
				if (cut_path[offset_prev] > cut_path[offset]) {
					this_top = y;
				}
			}
		} else {
			int best_score = INT_MAX;
			
			const int top_offset = (last_top - 1) * mask_w + x;
			const int mid_offset = last_top * mask_w + x;
			const int btm_offset = (last_top + 1) * mask_w + x;
			
			if (last_top > 0 && cut_mask[top_offset] && cut_path[top_offset] >= 0 && cut_path[top_offset] < best_score) {
				best_score = cut_path[top_offset];
				this_top = last_top - 1;
			}
			
			if (cut_mask[mid_offset] && cut_path[mid_offset] >= 0 && cut_path[mid_offset] < best_score) {
				best_score = cut_path[mid_offset];
				this_top = last_top;
			}
			
			if (last_top < mask_h - 1 && cut_mask[btm_offset] && cut_path[btm_offset] >= 0 && cut_path[btm_offset] < best_score) {
				best_score = cut_path[btm_offset];
				this_top = last_top + 1;
			}
			
			if (best_score == INT_MAX) {
				this_top = -1;
			}
		}
		
		// find the cut for the bottom of the patch
		if (last_btm < 0) {
			for (int y = mask_h/2; y < mask_h; y++) {
				const int offset = y * mask_w + x;
				if (!cut_mask[offset]) continue;
				
				if (this_btm < 0) {
					this_btm = y;
					continue;
				}
				
				const int offset_prev = this_btm * mask_w + x;
				if (cut_path[offset_prev] > cut_path[offset]) {
					this_btm = y;
				}
			}
		} else {
			int best_score = INT_MAX;
			
			const int top_offset = (last_btm - 1) * mask_w + x;
			const int mid_offset = last_btm * mask_w + x;
			const int btm_offset = (last_btm + 1) * mask_w + x;
			
			if (last_btm > 0 && cut_mask[top_offset] && cut_path[top_offset] >= 0 && cut_path[top_offset] < best_score) {
				best_score = cut_path[top_offset];
				this_btm = last_btm - 1;
			}
			
			if (cut_mask[mid_offset] && cut_path[mid_offset] >= 0 && cut_path[mid_offset] < best_score) {
				best_score = cut_path[mid_offset];
				this_btm = last_btm;
			}
			
			if (last_btm < mask_h - 1 && cut_mask[btm_offset] && cut_path[btm_offset] >= 0 && cut_path[btm_offset] < best_score) {
				best_score = cut_path[btm_offset];
				this_btm = last_btm + 1;
			}
			
			if (best_score == INT_MAX) {
				this_btm = -1;
			}
		}
		
		// write the cuts into the copy mask
		if (this_top >= 0) {
			for (int y = 0; y < this_top; y++) {
				const int offset = y * mask_w + x;
				copy_mask[offset] = 0;
			}
			
			last_top = this_top;
		}
		
		if (this_btm >= 0) {
			for (int y = this_btm + 1; y < mask_h; y++) {
				const int offset = y * mask_w + x;
				copy_mask[offset] = 0;
			}
			
			last_btm = this_btm;
		}
	}
	
	

	memset(cut_started, 0, mask_size);
	memset(cut_path, 0xFF, mask_size * sizeof(int));
	memset(cut_mask, 0, mask_size);
	
	// then we'll do a vertical cut, so we need to initialize the cut mask,
	// and after that we can start computing the optimal cut
	if (flags & PATCH_USE_LEFT) {
		int x_from = 0;
		int x_to = border_w;
		
		// TODO: do push if needed
		
		for (int x = x_from; x < x_to; x++)
		for (int y = 0; y < mask_h; y++) {
			const int offset = y * mask_w + x;
			cut_mask[offset] = 1;
		}
	}
	
	if (flags & PATCH_USE_RIGHT) {
		int x_from = mask_w - border_w;
		int x_to = mask_w;
		
		// TODO: do push if needed
		
		for (int x = x_from; x < x_to; x++)
		for (int y = 0; y < mask_h; y++) {
			const int offset = y * mask_w + x;
			cut_mask[offset] = 1;
		}
	}
	
	// now we can compute the optimal cut path
	for (int y = 0; y < mask_h; y++)
	for (int x = 0; x < mask_w; x++) {
		const int offset = y * mask_w + x;
		if (!cut_mask[offset]) continue;
		
		const int source_x = patch->x - border_w;
		const int source_y = patch->y - border_h;
		const int image_x = im_x - border_w;
		const int image_y = im_y - border_h;
		
		const int s_r = quilt_image_sample_r(source, source_x + x, source_y + y);
		const int s_g = quilt_image_sample_g(source, source_x + x, source_y + y);
		const int s_b = quilt_image_sample_b(source, source_x + x, source_y + y);
		
		const int i_r = quilt_image_sample_r(image, image_x + x, image_y + y);
		const int i_g = quilt_image_sample_g(image, image_x + x, image_y + y);
		const int i_b = quilt_image_sample_b(image, image_x + x, image_y + y);
		
		int this_score = 0;
		this_score += (s_r - i_r) * (s_r - i_r);
		this_score += (s_g - i_g) * (s_g - i_g);
		this_score += (s_b - i_b) * (s_b - i_b);
		
		if (!cut_started[x]) {
			cut_path[offset] = this_score;
			
			cut_started[x] = 1;
			continue;
		}
		
		int best_score = INT_MAX;
		
		const int lft_offset = (y - 1) * mask_w + x - 1;
		const int mid_offset = (y - 1) * mask_w + x;
		const int rgt_offset = (y - 1) * mask_w + x + 1;
		
		if (x > 0 && cut_mask[lft_offset] && cut_path[lft_offset] >= 0 && cut_path[lft_offset] < best_score) {
			best_score = cut_path[lft_offset];
		}
		
		if (cut_mask[mid_offset] && cut_path[mid_offset] >= 0 && cut_path[mid_offset] < best_score) {
			best_score = cut_path[mid_offset];
		}
		
		if (x < mask_w - 1 && cut_mask[rgt_offset] && cut_path[rgt_offset] >= 0 && cut_path[rgt_offset] < best_score) {
			best_score = cut_path[rgt_offset];
		}
		
		if (best_score == INT_MAX) {
			cut_path[offset] = INT_MAX;
		} else {
			cut_path[offset] = best_score + this_score;
		}
	}
	
	// and finally we can write the cut to the copy buffer
	int last_lft = -1;
	int last_rgt = -1;
	for (int y = mask_h - 1; y >= 0; y--) {
		int this_lft = -1;
		int this_rgt = -1;
		
		// find the cut for the top of the patch
		if (last_lft < 0) {
			for (int x = 0; x < mask_w/2; x++) {
				const int offset = y * mask_w + x;
				if (!cut_mask[offset]) continue;
				
				if (this_lft < 0) {
					this_lft = x;
					continue;
				}
				
				const int offset_prev = y * mask_w + this_lft;
				//const int offset_prev = this_lft * mask_w + x;
				if (cut_path[offset_prev] > cut_path[offset]) {
					this_lft = x;
				}
			}
		} else {
			int best_score = INT_MAX;
			
			const int lft_offset = y * mask_w + last_lft - 1;
			const int mid_offset = y * mask_w + last_lft;
			const int rgt_offset = y * mask_w + last_lft + 1;
			
			if (last_lft > 0 && cut_mask[lft_offset] && cut_path[lft_offset] >= 0 && cut_path[lft_offset] < best_score) {
				best_score = cut_path[lft_offset];
				this_lft = last_lft - 1;
			}
			
			if (cut_mask[mid_offset] && cut_path[mid_offset] >= 0 && cut_path[mid_offset] < best_score) {
				best_score = cut_path[mid_offset];
				this_lft = last_lft;
			}
			
			if (last_lft < mask_w - 1 && cut_mask[rgt_offset] && cut_path[rgt_offset] >= 0 && cut_path[rgt_offset] < best_score) {
				best_score = cut_path[rgt_offset];
				this_lft = last_lft + 1;
			}
			
			if (best_score == INT_MAX) {
				this_lft = -1;
			}
		}
		
		// find the cut for the bottom of the patch
		if (last_rgt < 0) {
			for (int x = mask_w/2; x < mask_w; x++) {
				const int offset = y * mask_w + x;
				if (!cut_mask[offset]) continue;
				
				if (this_rgt < 0) {
					this_rgt = x;
					continue;
				}
				
				//const int offset_prev = this_rgt * mask_w + x;
				const int offset_prev = y * mask_w + this_rgt;
				if (cut_path[offset_prev] > cut_path[offset]) {
					this_rgt = x;
				}
			}
		} else {
			int best_score = INT_MAX;
			
			const int lft_offset = y * mask_w + last_rgt - 1;
			const int mid_offset = y * mask_w + last_rgt;
			const int rgt_offset = y * mask_w + last_rgt + 1;
			
			if (last_rgt > 0 && cut_mask[lft_offset] && cut_path[lft_offset] >= 0 && cut_path[lft_offset] < best_score) {
				best_score = cut_path[lft_offset];
				this_rgt = last_rgt - 1;
			}
			
			if (cut_mask[mid_offset] && cut_path[mid_offset] >= 0 && cut_path[mid_offset] < best_score) {
				best_score = cut_path[mid_offset];
				this_rgt = last_rgt;
			}
			
			if (last_rgt < mask_w - 1 && cut_mask[rgt_offset] && cut_path[rgt_offset] >= 0 && cut_path[rgt_offset] < best_score) {
				best_score = cut_path[rgt_offset];
				this_rgt = last_rgt + 1;
			}
			
			if (best_score == INT_MAX) {
				this_rgt = -1;
			}
		}
		
		// write the cuts into the copy mask
		if (this_lft >= 0) {
			for (int x = 0; x < this_lft; x++) {
				const int offset = y * mask_w + x;
				copy_mask[offset] = 0;
			}
			
			last_lft = this_lft;
		}
		
		if (this_rgt >= 0) {
			for (int x = this_rgt + 1; x < mask_w; x++) {
				const int offset = y * mask_w + x;
				copy_mask[offset] = 0;
			}
			
			last_rgt = this_rgt;
		}
	}
	
	
	// finally, we use the copy mask to copy our patch into the image
	for (int y = 0; y < mask_h; y++)
	for (int x = 0; x < mask_w; x++) {
		const int offset = y * mask_w + x;
		if (!copy_mask[offset]) continue;
		
		const int r = quilt_image_sample_r(source, patch->x + x - border_w, patch->y + y - border_h);
		const int g = quilt_image_sample_g(source, patch->x + x - border_w, patch->y + y - border_h);
		const int b = quilt_image_sample_b(source, patch->x + x - border_w, patch->y + y - border_h);
		
		quilt_image_write_r(image, im_x + x - border_w, im_y + y - border_h, r);
		quilt_image_write_g(image, im_x + x - border_w, im_y + y - border_h, g);
		quilt_image_write_b(image, im_x + x - border_w, im_y + y - border_h, b);
	}
	
	free(copy_mask);
	free(cut_mask);
	free(cut_path);
	free(cut_started);
}

void quilt_patch_merge(quilt_image_t* image, quilt_patch_t* p, quilt_patch_t* q, int im_x, int im_y, int flags) {
	// TODO: assert patches being same size
	const int mask_w = p->width;
	const int mask_h = p->height;
	
	const int mask_size = mask_h * mask_h;

	char* copy_mask = malloc(mask_size);
	memset(copy_mask, 0, mask_size);
	
	int cut_x = 1; int cut_y = 1;
	int delta_x = 1; int delta_y = 1;
	
	if (flags & PATCH_BEGIN_TOP_RIGHT) {
		cut_y = 0;
		cut_x = mask_w - 2;
		delta_x = -1;
	} else if (flags & PATCH_BEGIN_BOTTOM_LEFT) {
		cut_y = mask_h - 1;
		delta_y = -1;
	} else if (flags & PATCH_BEGIN_BOTTOM_RIGHT) {
		cut_x = mask_w - 2;
		cut_y = mask_h - 2;
		delta_x = -1;
		delta_y = -1;
	} else if (!(flags & PATCH_BEGIN_TOP_LEFT)) {
		// TODO: error out
	}

	for (;;) {
		int best_score = -1;
		
		int best_x = cut_x;
		int best_y = cut_y;
		
		int next_x = cut_x + delta_x;
		int next_y = cut_y;
		
		if (next_x >= 0 && next_x < 16 && next_y >= 0 && next_y < 16) {
			const int p_r = quilt_image_sample_r(p->source, p->x + next_x, p->y + next_y);
			const int p_g = quilt_image_sample_g(p->source, p->x + next_x, p->y + next_y);
			const int p_b = quilt_image_sample_b(p->source, p->x + next_x, p->y + next_y);
			
			const int q_r = quilt_image_sample_r(q->source, q->x + next_x, q->y + next_y);
			const int q_g = quilt_image_sample_g(q->source, q->x + next_x, q->y + next_y);
			const int q_b = quilt_image_sample_b(q->source, q->x + next_x, q->y + next_y);
			
			int this_score = 0;
			this_score += (p_r - q_r) * (p_r - q_r);
			this_score += (p_g - q_g) * (p_g - q_g);
			this_score += (p_b - q_b) * (p_b - q_b);
			
			if (best_score < 0 || this_score < best_score) {
				best_x = next_x;
				best_y = next_y;
				
				best_score = this_score;
			}
		}
		
		next_x = cut_x;
		next_y = cut_y + delta_y;
		
		if (next_x >= 0 && next_x < 16 && next_y >= 0 && next_y < 16) {
			const int p_r = quilt_image_sample_r(p->source, p->x + next_x, p->y + next_y);
			const int p_g = quilt_image_sample_g(p->source, p->x + next_x, p->y + next_y);
			const int p_b = quilt_image_sample_b(p->source, p->x + next_x, p->y + next_y);
			
			const int q_r = quilt_image_sample_r(q->source, q->x + next_x, q->y + next_y);
			const int q_g = quilt_image_sample_g(q->source, q->x + next_x, q->y + next_y);
			const int q_b = quilt_image_sample_b(q->source, q->x + next_x, q->y + next_y);
			
			int this_score = 0;
			this_score += (p_r - q_r) * (p_r - q_r);
			this_score += (p_g - q_g) * (p_g - q_g);
			this_score += (p_b - q_b) * (p_b - q_b);
			
			if (best_score < 0 || this_score < best_score) {
				best_x = next_x;
				best_y = next_y;
				
				best_score = this_score;
			}
		}
		
		next_x = cut_x + delta_x;
		next_y = cut_y + delta_y;
		
		if (next_x >= 0 && next_x < 16 && next_y >= 0 && next_y < 16) {
			const int p_r = quilt_image_sample_r(p->source, p->x + next_x, p->y + next_y);
			const int p_g = quilt_image_sample_g(p->source, p->x + next_x, p->y + next_y);
			const int p_b = quilt_image_sample_b(p->source, p->x + next_x, p->y + next_y);
			
			const int q_r = quilt_image_sample_r(q->source, q->x + next_x, q->y + next_y);
			const int q_g = quilt_image_sample_g(q->source, q->x + next_x, q->y + next_y);
			const int q_b = quilt_image_sample_b(q->source, q->x + next_x, q->y + next_y);
			
			int this_score = 0;
			this_score += (p_r - q_r) * (p_r - q_r);
			this_score += (p_g - q_g) * (p_g - q_g);
			this_score += (p_b - q_b) * (p_b - q_b);
			
			if (best_score < 0 || this_score < best_score) {
				best_x = next_x;
				best_y = next_y;
				
				best_score = this_score;
			}
		}
		
		if (best_score < 0) break;
		
		cut_x = best_x;
		cut_y = best_y;
		
		const int offset = cut_y * mask_w + cut_x;
		copy_mask[offset] = 1;
		
		if (flags & PATCH_BEGIN_TOP_LEFT || flags & PATCH_BEGIN_BOTTOM_LEFT) {
			for (int x = 0; x < cut_x; x++) {
				const int offset = cut_y * mask_w + x;
				copy_mask[offset] = 1;
			}
		} else {
			for (int x = cut_x; x < mask_w; x++) {
				const int offset = cut_y * mask_w + x;
				copy_mask[offset] = 1;
			}
		}
	}
	
	for (int y = 0; y < mask_h; y++)
	for (int x = 0; x < mask_w; x++) {
		const int offset = y * mask_w + x;
		if (!copy_mask[offset]) {
			const int r = quilt_image_sample_r(p->source, p->x + x, p->y + y);
			const int g = quilt_image_sample_g(p->source, p->x + x, p->y + y);
			const int b = quilt_image_sample_b(p->source, p->x + x, p->y + y);
			
			quilt_image_write_r(image, im_x + x, im_y + y, r);
			quilt_image_write_g(image, im_x + x, im_y + y, g);
			quilt_image_write_b(image, im_x + x, im_y + y, b);
		} else {
			const int r = quilt_image_sample_r(q->source, q->x + x, q->y + y);
			const int g = quilt_image_sample_g(q->source, q->x + x, q->y + y);
			const int b = quilt_image_sample_b(q->source, q->x + x, q->y + y);
			
			quilt_image_write_r(image, im_x + x, im_y + y, r);
			quilt_image_write_g(image, im_x + x, im_y + y, g);
			quilt_image_write_b(image, im_x + x, im_y + y, b);
		}
	}
}