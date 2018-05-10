/*
 * Copyright (c) 2012-2013 Luc Verhaegen <libv@skynet.be>
 * Copyright (c) 2018 Alyssa Rosenzweig <alyssa@rosenzweig.io>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sub license,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial portions
 * of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "texture-swizzle.h"

#define ALIGN(x, y) (((x) + ((y) - 1)) & ~((y) - 1))

/* Spacing out individual bits. */

int space_filler_indices[16];

void
trans_generate_space_filler_indices()
{
	for (int i = 0; i < 16; ++i) {
		space_filler_indices[i] =
			((i & 0x8) << 3) |
			((i & 0x4) << 2) |
			((i & 0x2) << 1) |
			((i & 0x1) << 0);
	}
}

/* Indices only use every other bit. So, shifting one index over and OR'ing
 * with the other interleaves the indices */

static int
space_filler_index(int x, int y)
{
	return space_filler_indices[y ^ x] | (space_filler_indices[y] << 1);
}

void
trans_texture_swizzle(int width, int height, int bytes_per_pixel, int source_stride,
		   const uint8_t *pixels,
		   uint8_t *ldest)
{
	int block_pitch = ALIGN(width, 16) >> 4; 

	for (int y = 0; y < height; y++) {
		int block_y = y >> 4;
		int rem_y = y & 0x0F;

		for (int x = 0; x < width; x++) {
			int block_x = x >> 4;
			int rem_x = x & 0x0F;

			int index = space_filler_index(rem_x, rem_y);

			const uint8_t *source = &pixels[y * source_stride + bytes_per_pixel * x];

			uint8_t *dest = ldest + bytes_per_pixel * ((256 * (block_y * block_pitch + block_x)) + index);

			for (int b = 0; b < bytes_per_pixel; ++b)
				dest[b] = source[b];
		}
	}
}
