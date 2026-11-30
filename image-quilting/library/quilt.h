#ifndef QUILT_H
#define QUILT_H

#include "image.h"

void quilt_quilt(quilt_image_t* source, quilt_image_t* image);
void quilt_edges(quilt_image_t* source, quilt_image_t* edges, quilt_image_t* image, int t, int b, int l, int r);

#endif // QUILT_H