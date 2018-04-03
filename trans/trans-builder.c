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
trans_framebuffer_dimensions(struct mali_single_framebuffer *sfbd, int width, int height)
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
panfrost_clear(
		struct pipe_context *pipe,
		unsigned buffers,
		const union pipe_color_union *color,
		double depth, unsigned stencil)
{
	struct panfrost_context *ctx = panfrost_context(pipe);
	struct mali_single_framebuffer *fbd = &ctx->fragment_fbd;

	bool clear_color = buffers & PIPE_CLEAR_COLOR;
	bool clear_depth = buffers & PIPE_CLEAR_DEPTH;
	bool clear_stencil = buffers & PIPE_CLEAR_STENCIL;

	uint32_t packed_color =
		(normalised_float_to_u8(color->f[3]) << 24) |
		(normalised_float_to_u8(color->f[2]) << 16) |
		(normalised_float_to_u8(color->f[1]) <<  8) |
		(normalised_float_to_u8(color->f[0]) <<  0);

	/* Fields duplicated 4x for unknown reasons. Same in Utgard, too, which
	 * is doubly weird. */

	if (clear_color) {
		fbd->clear_color_1 = packed_color;
		fbd->clear_color_2 = packed_color;
		fbd->clear_color_3 = packed_color;
		fbd->clear_color_4 = packed_color;
	}

	if (clear_depth) {
		fbd->depth_buffer = ctx->depth_stencil_buffer;
		fbd->depth_buffer_enable = MALI_DEPTH_STENCIL_ENABLE;

		fbd->clear_depth_1 = depth;
		fbd->clear_depth_2 = depth;
		fbd->clear_depth_3 = depth;
		fbd->clear_depth_4 = depth;
	}

	if (clear_stencil) {
		fbd->depth_buffer = ctx->depth_stencil_buffer;
		fbd->depth_buffer_enable = MALI_DEPTH_STENCIL_ENABLE;

		fbd->clear_stencil = stencil;
	}

	/* Set flags based on what has been cleared */
	/* XXX: What do these flags mean? */
	int clear_flags = 0x00101100;

	if (clear_color && clear_depth && clear_stencil) {
		/* On a tiler like this, it's fastest to clear all three buffers at once */

		clear_flags |= MALI_CLEAR_FAST;
	} else {
		clear_flags |= MALI_CLEAR_SLOW;

		if (clear_stencil)
			clear_flags |= MALI_CLEAR_SLOW_STENCIL;
	}

	fbd->clear_flags = clear_flags;
}

/* nullForVertex */

struct mali_viewport
trans_viewport(int viewport_x0, int viewport_y0,
		  int viewport_x1, int viewport_y1)
{
	/* Viewport encoding is asymmetric. Purpose of the floats is unknown? */

	struct mali_viewport ret = {
		.floats = {
			-inff, -inff,
			inff, inff,
			0.000000f, 1.000000f,
		},
		.viewport0 = { viewport_x0, viewport_y0 },
		.viewport1 = { MALI_POSITIVE(viewport_x1), MALI_POSITIVE(viewport_y1) },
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

/* Generate a fragment job. This should be called once per frame. (According to
 * presentations, this is supposed to correspond to eglSwapBuffers) */

mali_ptr
trans_fragment_job(struct panfrost_context *ctx)
{
	/* The frame is complete and therefore the framebuffer descriptor is
	 * ready for linkage and upload */

	mali_ptr fbd = panfrost_upload(&ctx->cmdstream, &ctx->fragment_fbd, sizeof(ctx->fragment_fbd), false);

	/* Generate the fragment (frame) job */

	struct mali_job_descriptor_header header = {
		.job_type = JOB_TYPE_FRAGMENT,
		.job_index = 1,
	};

	struct mali_payload_fragment payload = {
		.min_tile_coord = MALI_COORDINATE_TO_TILE_MIN(0, 0, 0),
		.max_tile_coord = MALI_COORDINATE_TO_TILE_MAX(ctx->width, ctx->height, 0),
		.framebuffer = fbd | PANFROST_DEFAULT_FBD,
	};

	mali_ptr job_pointer = panfrost_upload(&ctx->cmdstream, &header, sizeof(header) - 4, true);
	panfrost_upload_sequential(&ctx->cmdstream, &payload, sizeof(payload));

	return job_pointer;
}

/* Eventually will be folded into Gallium driver */

void
trans_hook_gallium(struct pipe_context *pctx)
{
	pctx->clear = panfrost_clear;
}

/* Send undigested garbage to the hardware. Eventually, the hope is that this
 * will disappeared... but for now while we have hacks galore, this is an
 * entrypoint. Fills out appropriate fields in the context. */

void
trans_setup_hardware(struct panfrost_context *ctx)
{
  int fd = pandev_raw_open(), rc;
  
  if (fd < 0) {
    printf("Error opening kernel\n");
  }
  
  struct mali_ioctl_get_version get_version_0 = {
    .major =  10,
    .minor =   6,
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_GET_VERSION, &get_version_0);
  if (rc) printf("Error %d in GET_VERSION_0\n", rc);

  pandev_map_mtp(fd);
  
  struct mali_ioctl_set_flags set_flags_1 = {
    .create_flags = 00000000,
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_SET_FLAGS, &set_flags_1);
  if (rc) printf("Error %d in SET_FLAGS_1\n", rc);

  struct mali_ioctl_gpu_props_reg_dump gpu_props_reg_dump_2 = {
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_GPU_PROPS_REG_DUMP, &gpu_props_reg_dump_2);
  if (rc) printf("Error %d in GPU_PROPS_REG_DUMP_2\n", rc);

  struct mali_ioctl_get_context_id get_context_id_3 = {
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_GET_CONTEXT_ID, &get_context_id_3);
  if (rc) printf("Error %d in GET_CONTEXT_ID_3\n", rc);

  u64 alloc_gpu_va_4;
  pandev_standard_allocate(fd, 32, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD, &alloc_gpu_va_4);
  // 102000000
  u64 alloc_gpu_va_5;
  pandev_standard_allocate(fd, 1, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR | MALI_MEM_SAME_VA, &alloc_gpu_va_5);
  // 41000
  uint32_t *memory_5 = mmap64(NULL, 4096, 3, 1, fd, alloc_gpu_va_5);

  if (memory_5 == MAP_FAILED) printf("Error mapping memory_5\n");

  u64 alloc_gpu_va_6;
  pandev_standard_allocate(fd, 1, MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD, &alloc_gpu_va_6);
  // 102020000
  uint32_t *memory_6 = mmap64(NULL, 4096, 2, 1, fd, alloc_gpu_va_6);

  if (memory_6 == MAP_FAILED) printf("Error mapping memory_6\n");

  struct mali_ioctl_stream_create stream_create_7 = {
    .name = "stream_0",
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_STREAM_CREATE, &stream_create_7);
  if (rc) printf("Error %d in STREAM_CREATE_7\n", rc);

  u64 alloc_gpu_va_8;
  pandev_standard_allocate(fd, 64, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR, &alloc_gpu_va_8);
  // 102021000
  u64 alloc_gpu_va_9;
  pandev_standard_allocate(fd, 64, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR | MALI_MEM_SAME_VA, &alloc_gpu_va_9);
  // 41000
  uint32_t *memory_9 = mmap64(NULL, 262144, 3, 1, fd, alloc_gpu_va_9);

  if (memory_9 == MAP_FAILED) printf("Error mapping memory_9\n");

  u64 alloc_gpu_va_11;
  pandev_standard_allocate(fd, 8, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR, &alloc_gpu_va_11);
  // 102061000
  u64 alloc_gpu_va_12;
  pandev_general_allocate(fd, 4096, 1, 0, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_EX, &alloc_gpu_va_12);
  // 101000000
  uint32_t *shader_12 = mmap64(NULL, 4096, 3, 1, fd, alloc_gpu_va_12);

  if (shader_12 == MAP_FAILED) printf("Error mapping shader_12\n");

  struct mali_ioctl_stream_create stream_create_13 = {
    .name = "stream_1",
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_STREAM_CREATE, &stream_create_13);
  if (rc) printf("Error %d in STREAM_CREATE_13\n", rc);

  u64 alloc_gpu_va_14;
  pandev_standard_allocate(fd, 1, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_SAME_VA, &alloc_gpu_va_14);
  // 41000
  uint32_t *memory_14 = mmap64(NULL, 4096, 3, 1, fd, alloc_gpu_va_14);

  if (memory_14 == MAP_FAILED) printf("Error mapping memory_14\n");

  u64 alloc_gpu_va_15;
  pandev_standard_allocate(fd, 1, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR, &alloc_gpu_va_15);
  // 102069000
  uint32_t *framebuffer;
  posix_memalign((void **) &framebuffer, CACHE_LINE_SIZE, 4096*4096*4);
  slowfb_init((uint8_t*) (framebuffer + 144), 400, 320);
  struct mali_mem_import_user_buffer framebuffer_handle = { .ptr = (uint64_t) (uintptr_t) framebuffer, .length = 4096*4096*4 };
  struct mali_ioctl_mem_import mem_import_16 = {
    .phandle = (uint64_t) (uintptr_t) &framebuffer_handle,
    .type = MALI_MEM_IMPORT_TYPE_USER_BUFFER,
    .flags = MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR,
  };

  rc = pandev_ioctl(fd, MALI_IOCTL_MEM_IMPORT, &mem_import_16);
  if (rc) printf("Error %d in MEM_IMPORT_16\n", rc);

  uint64_t framebuffer_va = mem_import_16.gpu_va;
  u64 alloc_gpu_va_18;
  pandev_standard_allocate(fd, 126, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR, &alloc_gpu_va_18);
  // 1020e7000
  u64 alloc_gpu_va_19;
  pandev_standard_allocate(fd, 8, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR | MALI_MEM_SAME_VA, &alloc_gpu_va_19);
  // 41000
  uint32_t *memory_19 = mmap64(NULL, 32768, 3, 1, fd, alloc_gpu_va_19);

  if (memory_19 == MAP_FAILED) printf("Error mapping memory_19\n");

  u64 alloc_gpu_va_20;
  pandev_standard_allocate(fd, 32, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR | MALI_MEM_COHERENT_LOCAL | MALI_MEM_SAME_VA, &alloc_gpu_va_20);
  // 41000
  uint32_t *memory_20 = mmap64(NULL, 131072, 3, 1, fd, alloc_gpu_va_20);

  if (memory_20 == MAP_FAILED) printf("Error mapping memory_20\n");

  uint32_t *memory_11 = mmap64(NULL, 32768, 3, 1, fd, alloc_gpu_va_11);

  if (memory_11 == MAP_FAILED) printf("Error mapping memory_11\n");

  u64 alloc_gpu_va_21;
  pandev_general_allocate(fd, 32768, 1, 128, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR | MALI_MEM_GROW_ON_GPF, &alloc_gpu_va_21);
  // 102165000
  u64 alloc_gpu_va_24;
  pandev_standard_allocate(fd, 8, MALI_MEM_PROT_CPU_RD | MALI_MEM_PROT_CPU_WR | MALI_MEM_PROT_GPU_RD | MALI_MEM_PROT_GPU_WR | MALI_MEM_SAME_VA, &alloc_gpu_va_24);
  // 41000
  uint32_t *memory_24 = mmap64(NULL, 32768, 3, 1, fd, alloc_gpu_va_24);

  if (memory_24 == MAP_FAILED) printf("Error mapping memory_24\n");




  /* Store the relevant data back in the context */
  ctx->fd = fd;

  ctx->cmdstream.cpu = memory_19;
  ctx->cmdstream.gpu = alloc_gpu_va_19;

  ctx->scratchpad.cpu = memory_11;
  ctx->scratchpad.gpu = alloc_gpu_va_11;

  ctx->shaders.cpu = shader_12;
  ctx->shaders.gpu = alloc_gpu_va_12;

  //ctx->tiler_jc_list.cpu = memory_21;
  ctx->tiler_jc_list.gpu = alloc_gpu_va_21;

  //ctx->varyings.cpu = memory_20;
  ctx->varyings.gpu = alloc_gpu_va_20;

  ctx->framebuffer.cpu = framebuffer;
  ctx->framebuffer.gpu = framebuffer_va;
}
