#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include <sys/mman.h>

#include <mali-ioctl.h>

#include <sys/user.h>

/* From the kernel module */

#define MALI_MEM_MAP_TRACKING_HANDLE (3ull << 12)
#define MALI_CONTEXT_CREATE_FLAG_NONE 0

int
pandev_ioctl(int fd, unsigned long request, void *args)
{
	return ioctl(fd, request, args);
}

static int
pandev_get_driver_version(int fd, unsigned *major, unsigned *minor)
{
	int rc;

	/* Report old version for legacy mmap handling */
	struct mali_ioctl_get_version args = {
		.major = 11,
		.minor = 21
	};

	/* So far this seems to be the only ioctl that uses 0x80 for dir */
	rc = pandev_ioctl(fd, MALI_IOCTL_GET_VERSION, &args);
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

	return pandev_ioctl(fd, MALI_IOCTL_SET_FLAGS, &args);
}

static int
pandev_create_stream(int fd, const char *name, int *out)
{
	struct mali_ioctl_stream_create args = {};
	int rc;

	memcpy(args.name, name, strlen(name));

	rc = pandev_ioctl(fd, MALI_IOCTL_STREAM_CREATE, &args);
	if (rc)
		return rc;

	*out = args.fd;
	return 0;
}

int
pandev_allocate(int fd, int va_pages, int flags, void **cpu, u64 *gpu_va)
{
	union mali_ioctl_mem_alloc args = {
		.in.va_pages = va_pages,
		.in.commit_pages = va_pages,
		.in.flags = flags
	};

	int rc = pandev_ioctl(fd, MALI_IOCTL_MEM_ALLOC, &args);

	if (rc) {
		printf("allocation failed %d\n", rc);
		return rc;
	}

	void *map = mmap(NULL, va_pages * 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, args.out.gpu_va);

	if (map == MAP_FAILED) {
		printf("map failed\n");
		return -1;
	}

	*cpu = (void *) (uintptr_t) map;
	*gpu_va = (uintptr_t) map;

	return 0;
}

/* The Memmap Tracking Handle is necessary to be mapped for the kernel
 * driver to be happy. It is still unclear why this is mapped or what
 * we are supposed to dowith the mapped region. TODO
 */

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

	void *main_cpu;
	u64 main_gpu = 0;
	pandev_allocate(fd, 4096, 
		       MALI_MEM_PROT_CPU_RD |
		       MALI_MEM_PROT_CPU_WR |
		       MALI_MEM_PROT_GPU_RD |
		       MALI_MEM_PROT_GPU_WR |
		       MALI_MEM_SAME_VA, &main_cpu, &main_gpu);

	struct mali_jd_atom_v2 atoms[1] = {
		{
			.jc = main_gpu,
			.atom_number = 1,
			.core_req = MALI_JD_REQ_CS,
		}
	};

	struct mali_ioctl_job_submit js = {
		.addr = atoms,
		.nr_atoms = sizeof(atoms) / sizeof(atoms[0]),
		.stride = sizeof(atoms[0])
	};

	rc = pandev_ioctl(fd, MALI_IOCTL_JOB_SUBMIT, &js);

	if (rc) {
		printf("submit failed %d\n", rc);
		return rc;
	}

	printf("submit garbage job\n");

	return 0;
}
