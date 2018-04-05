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

#define _LARGEFILE64_SOURCE 1
#define CACHE_LINE_SIZE 1024 /* TODO */ 
#include <sys/mman.h>
#include "pandev.h"
#include "pipe/pipe.h"

/* TODO: Handle on newer hardware */
#define PANFROST_DEFAULT_FBD (MALI_SFBD)

#define MAX_DRAW_CALLS 4096
#define MAX_ATTRIBUTES 4096
#define MAX_VARYINGS   4096

#define PAN_DIRTY_ATTRIBUTES (1 << 0)
#define PAN_DIRTY_VARYINGS   (1 << 1)

struct panfrost_context {
	/* Gallium context */
	struct pipe_context base;

	/* TODO: DRM driver? */
	int fd;

	struct panfrost_memory cmdstream;
	struct panfrost_memory shaders;
	struct panfrost_memory scratchpad;
	struct panfrost_memory tiler_jc_list;
	struct panfrost_memory varying_mem;
	struct panfrost_memory framebuffer;

	/* Common framebuffer settings */
	int width;
	int height;

	/* Each render job has multiple framebuffer descriptors associated with
	 * it, used for various purposes with more or less the same format. The
	 * most obvious is the fragment framebuffer descriptor, which carries
	 * e.g. clearing information */
	
	struct mali_single_framebuffer fragment_fbd;

	/* Each draw has corresponding vertex and tiler payloads */
	struct mali_payload_vertex_tiler payload_vertex;
	struct mali_payload_vertex_tiler payload_tiler;

	/* The fragment shader binary itself is pointed here (for the tripipe) but
	 * also everything else in the shader core, including blending, the
	 * stencil/depth tests, etc. Refer to the presentations. */

	struct mali_shader_meta fragment_shader_core;

	/* A frame is composed of a starting set value job, a number of vertex
	 * and tiler jobs, linked to the fragment job at the end. See the
	 * presentations for more information how this works */

	int draw_count;

	mali_ptr set_value_job;
	mali_ptr vertex_jobs[MAX_DRAW_CALLS];
	mali_ptr tiler_jobs[MAX_DRAW_CALLS];

	mali_ptr depth_stencil_buffer;

	/* Dirty flags are setup like any other driver */
	int dirty;

	struct mali_attr attributes[MAX_ATTRIBUTES];
	int attribute_count;

	struct mali_attr varyings[MAX_VARYINGS];
	int varying_count;
	int varying_height;
};

static inline struct panfrost_context *
panfrost_context(struct pipe_context *pcontext)
{
	return (struct panfrost_context *) pcontext;
}

void trans_hook_gallium(struct pipe_context *pctx);

void
trans_invalidate_frame(struct panfrost_context *ctx);

void
trans_default_shader_backend(struct panfrost_context *ctx);

void
trans_emit_vertex_payload(struct panfrost_context *ctx);

void
trans_emit_tiler_payload(struct panfrost_context *ctx);

struct mali_single_framebuffer trans_emit_fbd(struct panfrost_context *ctx);

void
trans_new_frag_framebuffer(struct panfrost_context *ctx);

struct mali_viewport
trans_viewport(float depth_range_n, float depth_range_f,
		int viewport_x0, int viewport_y0,
		int viewport_x1, int viewport_y1);

void
trans_rasterizer_state(struct mali_payload_vertex_tiler *vt,
		float line_width,
		int front_face);

struct mali_attr trans_attr(size_t type_sz, int columns, int vertices);

mali_ptr
trans_fragment_job(struct panfrost_context *ctx);

mali_ptr
trans_set_value_job(struct panfrost_context *ctx);

mali_ptr
trans_vertex_tiler_job(struct panfrost_context *ctx, bool is_tiler);

void
trans_emit_for_draw(struct panfrost_context *ctx);

void
trans_queue_draw(struct panfrost_context *ctx);

void
trans_submit_frame(struct panfrost_context *ctx);

void
trans_setup_hardware(struct panfrost_context *ctx);

struct pipe_context *
panfrost_create_context(struct pipe_screen *screen, void *priv, unsigned flags);

#ifndef CALLOC_STRUCT
#define CALLOC_STRUCT(s) calloc(sizeof(struct s), 1)
#endif

#endif
