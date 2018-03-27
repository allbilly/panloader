/*
 * © Copyright 2018 The Panfrost Community
 *
 * This program is free software and is provided to you under the terms of the
 * GNU General Public License version 2 as published by the Free Software
 * Foundation, and any use by you of this program is subject to the terms
 * of such GNU licence.
 *
 * A copy of the licence is included with the program, and can also be obtained
 * from Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 *
 */

#ifndef __BUILDER_H__
#define __BUILDER_H__

#include "pandev.h"
#include "pipe/pipe.h"

/* TODO: Handle on newer hardware */
#define PANFROST_DEFAULT_FBD (MALI_SFBD)

struct panfrost_context {
	/* Gallium context */
	struct pipe_context base;

	/* TODO: Abstract memory better */
	uint8_t *cmdstream_ua;
	mali_ptr cmdstream_va;

	/* Common framebuffer settings */
	int width;
	int height;

	/* Each render job has multiple framebuffer descriptors associated with
	 * it, used for various purposes with more or less the same format. The
	 * most obvious is the fragment framebuffer descriptor, which carries
	 * e.g. clearing information */
	
	struct mali_single_framebuffer fragment_fbd;

	mali_ptr depth_stencil_buffer;
};

static inline struct panfrost_context *
panfrost_context(struct pipe_context *pcontext)
{
	return (struct panfrost_context *) pcontext;
}

void trans_hook_gallium(struct pipe_context *pctx);

void trans_framebuffer_dimensions(struct mali_single_framebuffer *sfbd, int width, int height);

struct mali_viewport
trans_viewport(int viewport_x0, int viewport_y0,
		int viewport_x1, int viewport_y1);

void
trans_rasterizer_state(struct mali_payload_vertex_tiler *vt,
		float line_width,
		int front_face);

struct mali_attr trans_attr(mali_ptr data, size_t type_sz, int columns, int vertices);

mali_ptr
trans_fragment_job(struct panfrost_context *ctx, mali_ptr fbd);

#endif
