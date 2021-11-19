#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include <assert.h>

#include <mali-ioctl.h>

#include <sys/user.h>

struct ptr {
	void *cpu;
	u64 gpu;
};

/* Valhall data structures demo */

struct ptr galloc(struct ptr *pool, size_t sz)
{
	sz = (sz + 4096) & ~4095; // ALIGN

	struct ptr tmp = *pool;
	pool->cpu += sz;
	pool->gpu += sz;
	return tmp;
}


#include "build/pack.h"

static u64 demo(struct ptr heap, struct ptr shaders)
{
	struct ptr output = galloc(&heap, 1024);

	uint8_t prog[] = {
		0xc0, 0xbe, 0xba, 0xfe, 0xca, 0xc0, 0x10, 0x01,
		0x80, 0x00, 0x00, 0x18, 0x02, 0x40, 0x61, 0x78
	};

	memcpy(shaders.cpu, prog, sizeof(prog));

	struct ptr fau = galloc(&heap, 1024);
	u64 *fau_cpu = fau.cpu;
	fau_cpu[0] = output.gpu;

	struct ptr resources = galloc(&heap, 1024);
	pan_pack(resources.cpu, RESOURCE, cfg) {
		//
	}

	struct ptr tsd = galloc(&heap, 1024);
	pan_pack(tsd.cpu, LOCAL_STORAGE, cfg) {
		cfg.tls_base_pointer = (1ull << 60);
	}

	struct ptr shader = galloc(&heap, 1024);
	pan_pack(shader.cpu, SHADER, cfg) {
		cfg.stage = MALI_SHADER_STAGE_COMPUTE;
		cfg.unk_2 = 1;
		cfg.register_allocation = MALI_SHADER_REGISTER_ALLOCATION_64_PER_THREAD;
		cfg.binary = shaders.gpu;
	}

	struct ptr jc = galloc(&heap, 1024);
	pan_pack(jc.cpu, JOB_HEADER, cfg) {
		cfg.type = MALI_JOB_TYPE_COMPUTE;
		cfg.index = 1;
	}
	pan_pack(jc.cpu + MALI_JOB_HEADER_LENGTH, COMPUTE_PAYLOAD, cfg) {
		cfg.workgroup_size_x = 1;
		cfg.workgroup_size_y = 1;
		cfg.workgroup_size_z = 1;
		cfg.workgroup_count_x = 1;
		cfg.workgroup_count_y = 1;
		cfg.workgroup_count_z = 1;

		cfg.unk_0 = 0x2;
		cfg.unk_1 = 0x8010;

		cfg.compute.fau_count = 1;
		cfg.compute.resources = resources.gpu;
		cfg.compute.shader = shader.gpu;
		cfg.compute.thread_storage = tsd.gpu;
		cfg.compute.fau = fau.gpu;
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

	printf("Trying to demo mali, fd %d\n", fd);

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

	printf("Set flags\n");

	if (pandev_map_mtp(fd) == MAP_FAILED)
		return -1;

	printf("Mapped mtp\n");

	struct ptr main = pandev_allocate(fd, 4096, 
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

	struct mali_jd_atom_v2 atoms[1] = {
		{
			.jc = demo(main, shader),
			.atom_number = 1,
			.core_req = MALI_JD_REQ_CS,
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

	printf("submitted\n");
	printf("result %" PRIx64 "\n", *((u64 *) main.cpu));

	return 0;
}
