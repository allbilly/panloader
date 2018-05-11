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


/* Space a group of 4-bits out. For instance, 0x7 -- that is, 0b111 -- would
 * become 0b10101 */

static inline int
space_bits_4(int i)
{
	return ((i & 0x8) << 3) |
		((i & 0x4) << 2) |
		((i & 0x2) << 1) |
		((i & 0x1) << 0);
}

/* Generate lookup table for the space filler curve. Note this is a 1:1
 * mapping, just with bits twiddled around. */

uint32_t space_filler[16][16];

void
trans_generate_space_filler_indices()
{
	for (int y = 0; y < 16; ++y) {
		for (int x = 0; x < 16; ++x) {
			space_filler[y][x] =
				space_bits_4(y ^ x) | (space_bits_4(y) << 1);
		}
	}
}

void
trans_texture_swizzle(int width, int height, int bytes_per_pixel, int source_stride,
		   const uint8_t *pixels,
		   uint8_t *ldest)
{
	int block_pitch = ALIGN(width, 16) >> 4; 

	/* Calculate maximum size, overestimating a bit */
	uint32_t sz = bytes_per_pixel * 256 * ((height >> 4) + 1) * block_pitch;

	for (int y = 0; y < height; ++y) {
		int block_y = y >> 4;
		int rem_y = y & 0x0F;
		int block_start_s = block_y * block_pitch * 256;
		int source_start = y * source_stride;

		for (int x = 0; x < width; ++x) {
			int block_x_s = (x >> 4) * 256;
			int rem_x = x & 0x0F;

			int index = space_filler[rem_y][rem_x];
			const uint8_t *source = &pixels[source_start + bytes_per_pixel * x];
			uint8_t *dest = ldest + bytes_per_pixel * (block_start_s + block_x_s + index);

			for (int b = 0; b < bytes_per_pixel; ++b)
				dest[b] = source[b];
		}
	}
}

void
trans_texture_swizzle_bpp4(int width, int height, int source_stride,
		   const uint32_t *pixels,
		   uint32_t *ldest)
{
	int block_pitch = ALIGN(width, 16) >> 4; 
	int bytes_per_pixel = 4;
	source_stride /= 4;

	/* Calculate maximum size, overestimating a bit */
	uint32_t sz = bytes_per_pixel * 256 * ((height >> 4) + 1) * block_pitch;

	for (int y = 0; y < height; ++y) {
		int block_y = y >> 4;
		int rem_y = y & 0x0F;
		int block_start_s = block_y * block_pitch * 256;
		int source_start = y * source_stride;

		for (int x = 0; x < width; ++x) {
			int block_x_s = (x >> 4) * 256;
			int rem_x = x & 0x0F;

			int index = space_filler[rem_y][rem_x];

			ldest[block_start_s + block_x_s + index] = pixels[source_start + x];
		}
	}
}

void
trans_texture_swizzle_bpp4_align16(int width, int height, int source_stride,
		   const uint32_t *pixels,
		   uint32_t *ldest)
{
	int block_pitch = width >> 4; 
	int bytes_per_pixel = 4;
	source_stride /= 4;

	/* calculate maximum size, overestimating a bit */
	uint32_t sz = bytes_per_pixel * 256 * ((height >> 4) + 1) * block_pitch;

	for (int y = 0; y < height; ++y) {
		int block_y = y >> 4;
		int rem_y = y & 0x0f;
		int block_start_s = block_y * block_pitch * 256;
		int source_start = y * source_stride;

		for (int x = 0; x < width; x += 16) {
			int block_x_s = (x >> 4) * 256;

			const uint32_t *src = pixels + source_start + x;
			uint32_t *dst = ldest + block_start_s + block_x_s;
			uint32_t *space = &space_filler[rem_y][0];

			for (int j = 0; j < 16; ++j) {
				dst[space[j]] = src[j];
			}
		}
	}
}

#include <stdbool.h>
#include <arm_neon.h>
void
trans_texture_swizzle_bpp4_align16_neon1(int width, int height, int source_stride,
		   const uint32_t *pixels,
		   uint32_t *ldest)
{
	int block_pitch = width >> 4; 
	int bytes_per_pixel = 4;
	source_stride /= 4;

	/* calculate maximum size, overestimating a bit */
	uint32_t sz = bytes_per_pixel * 256 * ((height >> 4) + 1) * block_pitch;

	for (int y = 0; y < height; ++y) {
		int block_y = y >> 4;
		int rem_y = y & 0x0f;
		int block_start_s = block_y * block_pitch * 256;
		int source_start = y * source_stride;


		uint32_t d_start = ((uintptr_t) ldest) + block_start_s;

		uintptr_t psrc = (uintptr_t) (pixels + source_start);
		uint32x2_t PSrc = vdup_n_u32(psrc);

		uintptr_t pdst = (uintptr_t) (ldest + block_start_s);
		uint32x2_t PDst = vdup_n_u32(pdst);

		uint32_t *space = &space_filler[rem_y][0];

		for (uint32_t x = 0; x < width; x += 32) {
			uint32x2_t X = vcreate_u32((uint64_t) x | ((((uint64_t) (x + 16)) << 32)));

			uint32x2_t Block_x_s = vshl_n_u32(X, 6);
			uint32x2_t X4 = vshl_n_u32(X, 2);

			uint32x2_t U_Src = vadd_u32(PSrc, X4);
			uint32x2_t U_Dst = vadd_u32(PDst, Block_x_s);

			for (int q = 0; q < 2; ++q) {
				const uint32_t *src = (const uint32_t *) vget_lane_u32(U_Src, q);
				uint32_t *dst = (uint32_t *) vget_lane_u32(U_Dst, q);

				for (int j = 0; j < 16; ++j) {
					dst[space[j]] = src[j];
				}
			}
		}
	}
}

#if 1
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#define TW 1920
#define TH 1080
void main() {
	trans_generate_space_filler_indices();

	uint8_t in[TW*TH*4];
	for(int i = 0; i < TW*TH*4; ++i) in[i] = i;

	uint8_t *out = malloc(TW*TH*4*2);

	for (int i = 0; i < 60; ++i) {
		trans_texture_swizzle_bpp4_align16_neon1(TW, TH, TW*4, (uint32_t *) in, (uint32_t *) out);
		//trans_texture_swizzle_bpp4_align16(TW, TH, TW*4, (uint32_t *) in, (uint32_t *) out);
		//trans_texture_swizzle_bpp4(TW, TH, TW*4, (uint32_t *) in, (uint32_t *) out);
		//trans_texture_swizzle(TW, TH, 4, TW*4, (uint32_t *) in, (uint32_t *) out);
	}

	uint8_t *reference = malloc(TW*TH*4*2);
	trans_texture_swizzle(TW, TH, 4, TW*4, (uint8_t *) in, (uint8_t *) reference);

	if(memcmp(reference, out, TW*TH*4)) printf("XXX\n");
}
#endif
