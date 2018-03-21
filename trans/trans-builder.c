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

/* Framebuffer descriptor buildup */

/* Set dimensions of the framebuffer */

void
trans_fbd_dimensions(struct mali_tentative_sfbd *sfbd, int width, int height)
{
	sfbd->width = MALI_POSITIVE(width);
	sfbd->height = MALI_POSITIVE(height);
}
