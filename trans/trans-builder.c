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

#include "trans-builder.h"

/* The trans builder, as used in the _trans_itory driver (hence the name,
 * obviously!), exposes a thin layer over the hardware. It exposes a low-level
 * API for building up the GPU memory data structures based on state. It
 * explicitly does _not_ attempt to model OpenGL or other high-level APIs. */

/* Framebuffer descriptor */

/* Set dimensions of the framebuffer */

void
trans_fbd_dimensions(struct mali_tentative_sfbd *sfbd, int width, int height)
{
	sfbd->width = MALI_POSITIVE(width);
	sfbd->height = MALI_POSITIVE(height);
}

/* Helpers used by the below functions */

/* Maps float 0.0-1.0 to int 0x00-0xFF */
uint8_t normalised_float_to_u8(float f) {
	return (uint8_t) (int) (f * 255.0f);
}

void
trans_fbd_clear_color(struct mali_tentative_sfbd *sfbd, float r, float g, float b, float a)
{
	uint32_t clear_color =
		(normalised_float_to_u8(a) << 24) |
		(normalised_float_to_u8(b) << 16) |
		(normalised_float_to_u8(g) <<  8) |
		(normalised_float_to_u8(r) <<  0);

	/* Field duplicated 4x for unknown reasons*/
	sfbd->clear_color_1 = clear_color;
	sfbd->clear_color_2 = clear_color;
	sfbd->clear_color_3 = clear_color;
	sfbd->clear_color_4 = clear_color;
}

/* nullForVertex */

struct nullForVertex
trans_nfv_default(int width, int height) {
	struct nullForVertex ret = {
		.floats = {
			-inff, -inff,
			inff, inff,
			0.000000f, 1.000000f,
		},
		.width = MALI_POSITIVE(width),
		.height = MALI_POSITIVE(height)
	};

	return ret;
}

/* Shared descriptor for attributes as well as varyings, which can be
 * considered like a matrix */

struct mali_attr
trans_attr(mali_ptr data, size_t type_sz, int columns, int vertices)
{
	int stride = type_sz * columns;

	struct mali_attr ret = {
		.elements = data | 1,
		.stride = stride,
		.size = stride * vertices
	};

	return ret;
}

/* Vertex/tiler payload */

void
trans_rasterizer_state(struct mali_payload_vertex_tiler *vt,
		float line_width,
		int front_face)
{
	vt->line_width = line_width;
	vt->gl_enables |= MALI_GL_FRONT_FACE(front_face);
}

/* Fragment payload */

struct mali_payload_fragment
trans_fragment_payload(int width, int height, mali_ptr fbd, enum mali_fbd_type type)
{
	struct mali_payload_fragment ret = {
		._min_tile_coord = MALI_COORDINATE_TO_TILE_MIN(0, 0, 0),
		._max_tile_coord = MALI_COORDINATE_TO_TILE_MAX(width, height, 0),
		.fbd = fbd | type,
	};

	return ret;
}
