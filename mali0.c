#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include <sys/mman.h>

#include <mali-ioctl.h>

#include <sys/user.h>

/* From Linux arch/arm/include/asm/page.h */

#define PAGE_SHIFT	12
#define PAGE_SIZE 	(1 << PAGE_SHIFT)
#define PAGE_MASK 	(~(PAGE_SIZE - 1))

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
		.major = 8,
		.minor = 2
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
pandev_general_allocate(int fd, int va_pages, int commit_pages, int extent, int flags, u64 *out)
{
	union mali_ioctl_mem_alloc args = {
		.in.va_pages = va_pages,
		.in.commit_pages = commit_pages,
		.in.extent = extent,
		.in.flags = flags
	};

	int rc = pandev_ioctl(fd, MALI_IOCTL_MEM_ALLOC, &args);

	if (rc)
		return rc;

	*out = args.out.gpu_va;

	return 0;
}

int
pandev_standard_allocate(int fd, int va_pages, int flags, u64 *out)
{
	return pandev_general_allocate(fd, va_pages, va_pages, 0, flags, out);
}

/**
 * Sync data to/from the GPU explicitly.
 * CPU is a pointer to the CPU-side buffer (CPU address space).
 * GPU is the GPU address to the GPU mapping.
 * Direction is one of MALI_SYNC_TO_DEVICE or MALI_SYNC_FROM_DEVICE
 *
 * Apparently (?), syncs must be page aligned, so a little excess is synced.
 *
 * TODO: Figure out exactly what and when data needs to be synced.
 */

static int
pandev_sync_gpu(int fd, u8* cpu, u64 gpu, size_t sz, int direction)
{
	struct mali_ioctl_sync sync = {
		.handle = gpu & PAGE_MASK,
		.user_addr = cpu - (gpu & ~PAGE_MASK),
		.size = (gpu & ~PAGE_MASK) + sz,
		.type = direction
	};

	return pandev_ioctl(fd, MALI_IOCTL_SYNC, &sync);
}

/* The Memmap Tracking Handle is necessary to be mapped for the kernel
 * driver to be happy. It is still unclear why this is mapped or what
 * we are supposed to dowith the mapped region. TODO
 */

u8*
pandev_map_mtp(int fd)
{
	return mmap(NULL, PAGE_SIZE, PROT_NONE, MAP_SHARED, fd, MALI_MEM_MAP_TRACKING_HANDLE);
}

int main(int argc, char **argv) {
	int fd = open("/dev/mali0", O_RDWR | O_NONBLOCK | O_CLOEXEC);
	int rc;
	unsigned major, minor;

	if (fd < 0)
		return fd;

	rc = pandev_get_driver_version(fd, &major, &minor);
	if (rc)
		return rc;

	printf("Found kernel driver version v%d.%d at /dev/mali0\n",
	       major, minor);

	if (pandev_map_mtp(fd) == MAP_FAILED)
		return -1;

	rc = pandev_set_flags(fd);
	if (rc)
		return rc;

	return 0;
}
