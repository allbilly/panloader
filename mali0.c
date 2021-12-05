#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include <assert.h>
#include <unistd.h>

#include <mali-ioctl.h>

#include <sys/user.h>

void
wrap_bmp_dump(char *buffer, int width, int height, int pitch, const char *filename);

unsigned MARK = 0;

struct ptr {
	void *cpu;
	u64 gpu;
};

/* Valhall data structures demo */

struct ptr galloc(struct ptr *pool, size_t sz)
{
	sz = (sz + 4096) & ~4095; // ALIGN

	struct ptr ret = {
		.cpu = pool->cpu + MARK,
		.gpu = pool->gpu + MARK
	};

	MARK += sz;

	return ret;
}

#include "build/pack.h"

#define HEAP_SIZE (0x200000)
#define HEAP_PAGES (HEAP_SIZE / 4096)

static u64 demo_tiler(struct ptr heap, struct ptr tiler_heap)
{
	struct ptr tiler_heap_descriptor = galloc(&heap, 1024);
	pan_pack(tiler_heap_descriptor.cpu, TILER_HEAP, cfg) {
		cfg.size = HEAP_SIZE;
		cfg.base = tiler_heap.gpu;
		cfg.bottom = tiler_heap.gpu;
		cfg.top = tiler_heap.gpu + cfg.size;
	}

	struct ptr tiler_context = galloc(&heap, 1024);
	pan_pack(tiler_context.cpu, TILER_CONTEXT, cfg) {
		cfg.hierarchy_mask = 0xaa;
		cfg.fb_width = 256;
		cfg.fb_height = 256;
		cfg.sample_pattern = MALI_SAMPLE_PATTERN_ROTATED_4X_GRID;
		cfg.heap = tiler_heap_descriptor.gpu;
	}

	return tiler_context.gpu;
}

static void
upload_shader(void *ptr, char *fn)
{
	FILE *fp = fopen(fn, "r");

	fseek(fp, 0L, SEEK_END);
	size_t size = ftell(fp);
	rewind(fp);

	fread(ptr, 1, size, fp);
	fclose(fp);
}

static u64 demo_idvs(struct ptr heap, struct ptr shaders, struct ptr tiler_heap, u64 tiler)
{
	upload_shader(shaders.cpu + 0, "vs.bin");
	upload_shader(shaders.cpu + 1024, "fs.bin");
	upload_shader(shaders.cpu + 2048, "vary.bin");

	float position[] = {
		0.0, 0.0,
		256.0, 0.0,
		128.0, 256.0,
	};

	struct ptr positions = galloc(&heap, 1024);
	memcpy(positions.cpu, position, sizeof(position));

	float colour[] = {
		1.0, 0.0, 0.0,
		0.0, 1.0, 0.0,
		0.0, 0.0, 1.0,
	};

	struct ptr colours = galloc(&heap, 1024);
	memcpy(colours.cpu, colour, sizeof(colour));

	struct ptr vertex_buffers = galloc(&heap, 1024);
	pan_pack(vertex_buffers.cpu, ATTRIBUTE, cfg) {
		cfg.instancing = MALI_INSTANCING_PER_VERTEX;
		cfg.format = (MALI_RG32F << 12) | MALI_RGB_COMPONENT_ORDER_RGB1;
		cfg.table = 1;
		cfg.buffer_index = 2;
		cfg.stride = 8;
	}

	pan_pack(vertex_buffers.cpu + 0x20, ATTRIBUTE, cfg) {
		cfg.instancing = MALI_INSTANCING_PER_VERTEX;
		cfg.format = (MALI_RGB32F << 12) | MALI_RGB_COMPONENT_ORDER_RGB1;
		cfg.table = 1;
		cfg.buffer_index = 3;
		cfg.stride = 12;
	}

	pan_pack(vertex_buffers.cpu + 0x40, BUFFER, cfg) {
		cfg.address = positions.gpu;
		cfg.size = sizeof(position);
	}

	pan_pack(vertex_buffers.cpu + 0x60, BUFFER, cfg) {
		cfg.address = colours.gpu;
		cfg.size = sizeof(colour);
	}

	struct ptr resources = galloc(&heap, 1024);
	pan_pack(resources.cpu + pan_size(RESOURCE), RESOURCE, cfg) {
		cfg.address = vertex_buffers.gpu;
		cfg.size = 0x20 * 4;
	}

	struct ptr tsd = galloc(&heap, 1024);
	pan_pack(tsd.cpu, LOCAL_STORAGE, cfg) {
		cfg.tls_base_pointer = (1ull << 60);
	}

	struct ptr shader_vs = galloc(&heap, 1024);
	pan_pack(shader_vs.cpu, SHADER_PROGRAM, cfg) {
		cfg.stage = MALI_SHADER_STAGE_VERTEX;
		cfg.primary_shader = false; //XXX
		cfg.register_allocation = MALI_SHADER_REGISTER_ALLOCATION_32_PER_THREAD;
		cfg.preload.vertex.linear_id = true;
		cfg.preload.vertex.vertex_id = true;
		cfg.preload.vertex.instance_id = true;
		cfg.binary = shaders.gpu;
	}

	struct ptr shader_cs = galloc(&heap, 1024);
	pan_pack(shader_cs.cpu, SHADER_PROGRAM, cfg) {
		cfg.stage = MALI_SHADER_STAGE_VERTEX;
		cfg.primary_shader = true; //XXX
		cfg.register_allocation = MALI_SHADER_REGISTER_ALLOCATION_32_PER_THREAD;
		cfg.preload.vertex.linear_id = true;
		cfg.preload.vertex.vertex_id = true;
		cfg.preload.vertex.instance_id = true;
		cfg.binary = shaders.gpu + 2048;
	}

	struct ptr shader_fs = galloc(&heap, 1024);
	pan_pack(shader_fs.cpu, SHADER_PROGRAM, cfg) {
		cfg.stage = MALI_SHADER_STAGE_FRAGMENT;
		cfg.primary_shader = true;
		cfg.register_allocation = MALI_SHADER_REGISTER_ALLOCATION_32_PER_THREAD;
		cfg.preload.fragment.coverage = true;
		cfg.preload.fragment.sample_mask_id = true;
		cfg.binary = shaders.gpu + 1024;
	}

	struct ptr zs = galloc(&heap, 1024);
	pan_pack(zs.cpu, DEPTH_STENCIL, cfg) {
		cfg.front_compare_function = MALI_FUNC_ALWAYS;
		cfg.front_stencil_fail = MALI_STENCIL_OP_KEEP;
		cfg.front_depth_fail = MALI_STENCIL_OP_KEEP;
		cfg.front_depth_pass = MALI_STENCIL_OP_KEEP;
		cfg.back_compare_function = MALI_FUNC_ALWAYS;
		cfg.back_stencil_fail = MALI_STENCIL_OP_KEEP;
		cfg.back_depth_fail = MALI_STENCIL_OP_KEEP;
		cfg.back_depth_pass = MALI_STENCIL_OP_KEEP;
		cfg.stencil_test_enable = false;
		cfg.front_write_mask = 0xFF;
		cfg.front_value_mask = 0xFF;
		cfg.back_write_mask = 0xFF;
		cfg.back_value_mask = 0xFF;
		cfg.unk_1 = true;
		cfg.unk_2 = true;
		cfg.depth_function = MALI_FUNC_ALWAYS;
	}

	struct ptr fau = galloc(&heap, 1024);
	float blob_fau[] = {
		128.0, 128.0, 0.5, 0.0,
		128.0, 128.0, 0.5, 0.0,
		0.0, 0.0
	};
	memcpy(fau.cpu, blob_fau, sizeof(blob_fau));

	struct ptr blend = galloc(&heap, 1024);
	pan_pack(blend.cpu, BLEND, cfg) {
		cfg.enable = true;

		cfg.equation.rgb.a = MALI_BLEND_OPERAND_A_SRC;
		cfg.equation.rgb.b = MALI_BLEND_OPERAND_B_SRC;
		cfg.equation.rgb.c = MALI_BLEND_OPERAND_C_ZERO;
		cfg.equation.alpha.a = MALI_BLEND_OPERAND_A_SRC;
		cfg.equation.alpha.b = MALI_BLEND_OPERAND_B_SRC;
		cfg.equation.alpha.c = MALI_BLEND_OPERAND_C_ZERO;
		cfg.equation.color_mask = 0xF;

		cfg.internal.mode = MALI_BLEND_MODE_OPAQUE;
		cfg.internal.fixed_function.num_comps = 4;
		cfg.internal.fixed_function.conversion.memory_format = (MALI_RGBA8_TB << 12);
		cfg.internal.fixed_function.conversion.register_format = MALI_REGISTER_FILE_FORMAT_F16;
	}

	struct ptr jc = galloc(&heap, 1024);
	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, HEADER, cfg) {
		cfg.type = MALI_JOB_TYPE_IDVS_HELPER;
		cfg.index = 1;
	}
	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, PRIMITIVE, cfg) {
		cfg.draw_mode = MALI_DRAW_MODE_TRIANGLES;
		cfg.first_provoking_vertex = false;
		cfg.index_count = 3;
		cfg.secondary_shader = true;
	}

	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, COUNTS, cfg) {
		cfg.instance_count = 1;
		cfg.vertex_output_bytes = 32;
		cfg.fragment_input_bytes = 16;
	}

	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, TILER, cfg) {
		cfg.address = tiler;
	}

	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, SCISSOR, cfg) {
		cfg.scissor_maximum_x = 255;
		cfg.scissor_maximum_y = 255;
	}

	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, PRIMITIVE_SIZE, cfg) {
		cfg.constant = 1.0;
	}

	pan_section_pack(jc.cpu, IDVS_HELPER_JOB, DRAW, cfg) {
		cfg.pixel_kill_operation = MALI_PIXEL_KILL_WEAK_EARLY;
		cfg.zs_update_operation = MALI_PIXEL_KILL_WEAK_EARLY;
		cfg.allow_forward_pixel_to_kill = true;
		cfg.allow_forward_pixel_to_be_killed = true;
		cfg.alpha_one_store = true;
		cfg.clear_colour_depth_no_msaa = false;
		cfg.front_face_ccw = true;
		cfg.minimum_z = 0.0;
		cfg.maximum_z = 1.0;
		cfg.sample_mask = 0xFFFF;
		cfg.multisample_enable = true;

		cfg.position.thread_storage = tsd.gpu;
		cfg.position.shader = shader_vs.gpu;
		cfg.position.fau = fau.gpu;
		cfg.position.fau_count = sizeof(blob_fau) / sizeof(u64);
		cfg.position.resources = resources.gpu | 0xC;

		cfg.varying.thread_storage = tsd.gpu;
		cfg.varying.shader = shader_cs.gpu;
		cfg.varying.fau = fau.gpu;
		cfg.varying.fau_count = sizeof(blob_fau) / sizeof(u64);
		cfg.varying.resources = resources.gpu | 0xC;

		cfg.fragment.shader = shader_fs.gpu;
		cfg.fragment.thread_storage = tsd.gpu;

		cfg.blend = blend.gpu;
		cfg.depth_stencil = zs.gpu;
	}

	return jc.gpu;
}

static u64 demo_frag(struct ptr heap, struct ptr shaders, uint64_t tiler, struct ptr rt0)
{
	struct ptr samples = galloc(&heap, 1024);
	uint16_t *sample = samples.cpu;
	uint16_t samples_arr[] = {
		96, 32, 224, 96, 32, 160, 160, 224
	};
	memcpy(samples.cpu, samples_arr, sizeof(samples_arr));

	sample[64] = 128;
	sample[65] = 128;

	struct ptr framebuffer = galloc(&heap, 1024);
	pan_pack(framebuffer.cpu, FRAMEBUFFER_PARAMETERS, cfg) {
		cfg.sample_locations = samples.gpu;
		cfg.width = 256;
		cfg.height = 256;
		cfg.bound_max_x = 255;
		cfg.bound_max_y = 255;
		cfg.sample_count = 4;
		cfg.sample_pattern = MALI_SAMPLE_PATTERN_ROTATED_4X_GRID;
		cfg.effective_tile_size = 256;
		cfg.render_target_count = 1;
		cfg.color_buffer_allocation = 4096;
		cfg.z_internal_format = MALI_Z_INTERNAL_FORMAT_D24;
		cfg.tiler = tiler;
	}

	pan_pack(framebuffer.cpu + pan_size(FRAMEBUFFER), RENDER_TARGET, cfg) {
		cfg.internal_format = MALI_COLOR_BUFFER_INTERNAL_FORMAT_R8G8B8A8;
		cfg.writeback_block_format = MALI_BLOCK_FORMAT_LINEAR;
		cfg.write_enable = true;
		cfg.writeback_format = MALI_COLOR_FORMAT_R8G8B8A8;
		cfg.writeback_msaa = MALI_MSAA_AVERAGE;
		cfg.swizzle = 0x60A;
		cfg.dithering_enable = true;
		cfg.clean_pixel_write_enable = true;
		cfg.rgb.base = rt0.gpu;
		cfg.rgb.row_stride = 256*4;

		// Black background
		cfg.clear.color_0 = 0xFF000000;
		cfg.clear.color_1 = 0xFF000000;
		cfg.clear.color_2 = 0xFF000000;
		cfg.clear.color_3 = 0xFF000000;
	}

	struct ptr jc = galloc(&heap, 1024);
	pan_section_pack(jc.cpu, FRAGMENT_JOB, HEADER, cfg) {
		cfg.type = MALI_JOB_TYPE_FRAGMENT;
		cfg.index = 1;
	}

	pan_section_pack(jc.cpu, FRAGMENT_JOB, PAYLOAD, cfg) {
		cfg.bound_max_x = 15;
		cfg.bound_max_y = 15;
		cfg.framebuffer = framebuffer.gpu | 1;
	}

	return jc.gpu;
}


/* From the kernel module */

#define MALI_MEM_MAP_TRACKING_HANDLE (3ull << 12)
#define MALI_CONTEXT_CREATE_FLAG_NONE 0

static int
pandev_get_driver_version(int fd, unsigned *major, unsigned *minor)
{
	struct mali_ioctl_get_version args = { };
	int rc = ioctl(fd, MALI_IOCTL_GET_VERSION, &args);

	if (rc)
		return rc;

	*major = args.major;
	*minor = args.minor;

	return 0;
}

static int
pandev_set_flags(int fd)
{
	struct mali_ioctl_set_flags args = {
		.create_flags = MALI_CONTEXT_CREATE_FLAG_NONE
	};

	return ioctl(fd, MALI_IOCTL_SET_FLAGS, &args);
}

struct ptr
pandev_allocate(int fd, int va_pages, int flags)
{
	union mali_ioctl_mem_alloc args = {
		.in.va_pages = va_pages,
		.in.commit_pages = va_pages,
		.in.flags = flags
	};

	int rc = ioctl(fd, MALI_IOCTL_MEM_ALLOC, &args);
	assert (rc == 0);

	void *map = mmap(NULL, va_pages * 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, args.out.gpu_va);
	assert (map != MAP_FAILED);

	memset((void *) (uintptr_t) map, 0, va_pages * 4096);

	return (struct ptr) {
		.cpu = (void *) (uintptr_t) map,
		.gpu = (uintptr_t) map
	};
}

u8*
pandev_map_mtp(int fd)
{
	return mmap(NULL, 4096, PROT_NONE, MAP_SHARED, fd, MALI_MEM_MAP_TRACKING_HANDLE);
}

int main(int argc, char **argv) {
	int fd = open("/dev/mali0", O_RDWR | O_NONBLOCK | O_CLOEXEC);
	int rc;
	unsigned major, minor;

	if (argc != 2) {
		fprintf(stderr, "usage: mali0 [output.bmp]\n");
		return 1;
	}

	if (fd < 0)
		return fd;

	rc = pandev_get_driver_version(fd, &major, &minor);
	if (rc) {
		printf("Failed to get driver version: %d\n", rc);
		return rc;
	}

	printf("Found kernel driver version v%d.%d at /dev/mali0\n",
	       major, minor);

	rc = pandev_set_flags(fd);
	if (rc) {
		printf("Failed to set flags %d\n", rc);
		return rc;
	}

	if (pandev_map_mtp(fd) == MAP_FAILED)
		return -1;

	struct ptr main = pandev_allocate(fd, 4096, 
		       MALI_MEM_PROT_CPU_RD |
		       MALI_MEM_PROT_CPU_WR |
		       MALI_MEM_PROT_GPU_RD |
		       MALI_MEM_PROT_GPU_WR |
		       MALI_MEM_SAME_VA);

	struct ptr rt0 = pandev_allocate(fd, (256*256*4)/4096, 
		       MALI_MEM_PROT_CPU_RD |
		       MALI_MEM_PROT_CPU_WR |
		       MALI_MEM_PROT_GPU_RD |
		       MALI_MEM_PROT_GPU_WR |
		       MALI_MEM_SAME_VA);

	struct ptr shader = pandev_allocate(fd, 4096, 
		       MALI_MEM_PROT_CPU_RD |
		       MALI_MEM_PROT_CPU_WR |
		       MALI_MEM_PROT_GPU_RD |
		       MALI_MEM_PROT_GPU_EX |
		       MALI_MEM_SAME_VA);

	struct ptr tiler_heap = pandev_allocate(fd, HEAP_PAGES, 
		       MALI_MEM_PROT_CPU_RD |
		       MALI_MEM_PROT_CPU_WR |
		       MALI_MEM_PROT_GPU_RD |
		       MALI_MEM_PROT_GPU_WR |
		       MALI_MEM_COHERENT_LOCAL |
		       MALI_MEM_SAME_VA);

	u64 tiler = demo_tiler(main, tiler_heap);

	struct mali_jd_atom_v2 atoms[] = {
		{
			.jc = demo_idvs(main, shader, tiler_heap, tiler),
			.atom_number = 1,
			.core_req = MALI_JD_REQ_CS | MALI_JD_REQ_T | MALI_JD_REQ_CF | MALI_JD_REQ_COHERENT_GROUP,
		},
		{
			.jc = demo_frag(main, shader, tiler, rt0),
			.atom_number = 2,
			.core_req = MALI_JD_REQ_FS,
			.pre_dep[0].atom_id = 1,
			.pre_dep[0].dependency_type = MALI_JD_DEP_TYPE_DATA,
		}
	};

	struct mali_ioctl_job_submit js = {
		.addr = atoms,
		.nr_atoms = sizeof(atoms) / sizeof(atoms[0]),
		.stride = sizeof(atoms[0])
	};

	rc = ioctl(fd, MALI_IOCTL_JOB_SUBMIT, &js);

	if (rc) {
		printf("submit failed %d\n", rc);
		return rc;
	}

	usleep(1000);
	printf("submitted\n");
	printf("result %" PRIx64 "\n", *((u64 *) rt0.cpu));

	wrap_bmp_dump(rt0.cpu, 256, 256, 256*4, argv[1]);

	return 0;
}
