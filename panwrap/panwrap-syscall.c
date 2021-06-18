/*
 * © Copyright 2017 The Panfrost Community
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

#define BIONIC_IOCTL_NO_SIGNEDNESS_OVERLOAD
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <linux/ioctl.h>
#include <math.h>
#include <sys/mman.h>
#include <unistd.h>
#include <linux/limits.h>
#include <sys/stat.h>
#include <errno.h>
#include <ctype.h>

#include <mali-ioctl.h>
#include <mali-props.h>
#include <list.h>
#include "panwrap.h"
#include "wrap.h"

static pthread_mutex_t l;
static void __attribute__((constructor)) panloader_constructor(void) {
	pthread_mutexattr_t mattr;

	pthread_mutexattr_init(&mattr);
	pthread_mutexattr_settype(&mattr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&l, &mattr);
	pthread_mutexattr_destroy(&mattr);
}

#define IOCTL_CASE(request) (_IOWR(_IOC_TYPE(request), _IOC_NR(request), \
				   _IOC_SIZE(request)))

struct ioctl_info {
	const char *name;
};

struct device_info {
	const char *name;
	const struct ioctl_info info[MALI_IOCTL_TYPE_COUNT][_IOC_NR(0xffffffff)];
};

typedef void* (mmap_func)(void *, size_t, int, int, int, loff_t);
typedef int (open_func)(const char *, int flags, ...);

#define IOCTL_TYPE(type) [type - MALI_IOCTL_TYPE_BASE] =
#define IOCTL_INFO(n) [_IOC_NR(MALI_IOCTL_##n)] = { .name = #n }
static struct device_info mali_info = {
	.name = "mali",
	.info = {
		IOCTL_TYPE(0x80) {
			IOCTL_INFO(GET_VERSION),
#ifndef dvalin
		},
		IOCTL_TYPE(0x82) {
#endif
			IOCTL_INFO(MEM_ALLOC),
			IOCTL_INFO(MEM_IMPORT),
			IOCTL_INFO(MEM_COMMIT),
			IOCTL_INFO(MEM_QUERY),
			IOCTL_INFO(MEM_FREE),
			IOCTL_INFO(MEM_FLAGS_CHANGE),
			IOCTL_INFO(MEM_ALIAS),
			IOCTL_INFO(SYNC),
#ifndef dvalin
			IOCTL_INFO(GPU_PROPS_REG_DUMP),
			IOCTL_INFO(GET_VERSION_NEW),
#endif
			IOCTL_INFO(JOB_SUBMIT),
		},
	},
};
#undef IOCTL_INFO
#undef IOCTL_TYPE

static inline const struct ioctl_info *
ioctl_get_info(unsigned long int request)
{
	return &mali_info.info[_IOC_TYPE(request) - MALI_IOCTL_TYPE_BASE]
	                      [_IOC_NR(request)];
}

static int mali_fd = 0;
static LIST_HEAD(allocations);
static LIST_HEAD(mmaps);

#define LOCK()   pthread_mutex_lock(&l);
#define UNLOCK() pthread_mutex_unlock(&l)

/**
 * Overriden libc functions start here
 */
static inline int
panwrap_open_wrap(open_func *func, const char *path, int flags, va_list args)
{
	mode_t mode = 0;
	int ret;

	if (flags & O_CREAT) {
		mode = (mode_t) va_arg(args, int);
		ret = func(path, flags, mode);
	} else {
		ret = func(path, flags);
	}

	LOCK();
	if (ret != -1 && strcmp(path, "/dev/mali0") == 0)
		mali_fd = ret;
	UNLOCK();

	return ret;
}

//#ifdef IS_OPEN64_SEPERATE_SYMBOL
int
open(const char *path, int flags, ...)
{
	PROLOG(open);
	va_list args;
	va_start(args, flags);
	int o = panwrap_open_wrap(orig_open, path, flags, args);
	va_end(args);
	return o;
}
//#endif

int
open64(const char *path, int flags, ...)
{
	PROLOG(open64);
	va_list args;
	va_start(args, flags);
	int o = panwrap_open_wrap(orig_open64, path, flags, args);
	va_end(args);
	return o;
}

int
close(int fd)
{
	PROLOG(close);

        /* Intentionally racy: prevents us from trying to hold the global mutex
         * in calls from system libraries */
        if (fd <= 0 || !mali_fd || fd != mali_fd)
                return orig_close(fd);

	LOCK();
	if (!fd || fd != mali_fd) {
		mali_fd = 0;
	}
	UNLOCK();

	return orig_close(fd);
}

/* HW version */
static bool bifrost = false;
static unsigned product_id;
int allocation_number = 0;

/* Parse proc */
static void
guess_mali_fd(int fd)
{
	char path[128] = { 0 };
	snprintf(path, sizeof(path) - 1, "/proc/self/fd/%d", fd);
	char followed[128] = { 0 };
	int count = readlink(path, followed, sizeof(followed) - 1);
	const char *mali0 = "/dev/mali0";

	if ((count == strlen(mali0)) && (strncmp(followed, mali0, count) == 0))
		mali_fd = fd;
}

/* XXX: Android has a messed up ioctl signature */
int ioctl(int fd, int _request, ...)
{
	PROLOG(ioctl);
	unsigned long int request = _request;
	int ioc_size = _IOC_SIZE(request);
	int ret;
	void *ptr;

#ifdef dvalin
	if (request & 0x0F00)
		ioc_size = 1;
#endif

	if (ioc_size) {
		va_list args;

		va_start(args, _request);
		ptr = va_arg(args, void *);
		va_end(args);
	} else {
		ptr = NULL;
	}

	guess_mali_fd(fd);

	if (fd && fd != mali_fd)
		return orig_ioctl(fd, request, ptr);

	LOCK();

	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_JOB_SUBMIT)) {
		const struct mali_ioctl_job_submit *js = ptr;
		struct mali_jd_atom_v2 *atoms = js->addr;
		printf("[WRAP] Submitting %d atoms\n", js->nr_atoms);

		for (unsigned i = 0; i < js->nr_atoms; ++i)
                        pandecode_jc(atoms[i].jc, bifrost, product_id);
	}

	mali_ptr alloc_va_pages = 0;

	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_MEM_ALLOC)) {
		const union mali_ioctl_mem_alloc *args = ptr;

#ifdef dvalin
		alloc_va_pages = args->in.va_pages;
#else
		alloc_va_pages = args->inout.va_pages;
#endif
	}

	{
		char version_str[128] = { 0 };
		struct mali_ioctl_get_ddk_version version = {
			.buffer = (u64) (uintptr_t) version_str,
			.size = sizeof(version_str)
		};

		int my_ret = orig_ioctl(fd, MALI_IOCTL_GET_DDK_VERSION, &version);
		printf("my ret %d\n", my_ret);
		printf("DDK version %s\n", version_str);
	}

	ret = orig_ioctl(fd, request, ptr);
	printf("/ %d\n", ret);

	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_GET_VERSION)) {
		const struct mali_ioctl_get_version *args = ptr;
		int _ref = MALI_IOCTL_GET_VERSION;
		printf("%" PRIx32 " %" PRIx32 "\n", _request, _ref);
		printf("Using UKU version %u.%u\n", args->major, args->minor);

		char version_str[128] = { 0 };
		struct mali_ioctl_get_ddk_version version = {
			.buffer = (u64) (uintptr_t) version_str,
			.size = sizeof(version_str)
		};

		int my_ret = orig_ioctl(fd, MALI_IOCTL_GET_DDK_VERSION, &version);
		printf("my ret %d\n", my_ret);
		printf("DDK version %s\n", version_str);
	}

	/* Track memory allocation if needed  */
	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_MEM_ALLOC)) {
		const union mali_ioctl_mem_alloc *args = ptr;

#ifdef dvalin
		mali_ptr va = args->out.gpu_va;
		u64 flags = args->out.flags;
#else
		mali_ptr va = args->inout.gpu_va;
		u64 flags = args->inout.flags;
#endif

		panwrap_track_allocation(va, flags, allocation_number++, alloc_va_pages * 4096);
	}

#ifndef dvalin
	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_GPU_PROPS_REG_DUMP)) {
		const struct mali_ioctl_gpu_props_reg_dump *dump = ptr;
		product_id = dump->core.product_id;
		/* based on mali_kbase_gpu_id.h and mali_kbase_hw.c */
		if (product_id >> 12 == 6 && product_id != 0x6956 /* T60x */)
			bifrost = true;
	}
#else
       if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_GET_GPUPROPS)) {
               const struct mali_ioctl_get_gpuprops *dump = ptr;
               if (dump && dump->size) {
                       u32 *buf = (u32 *)dump->buffer;
                       product_id = buf[1];
                       fprintf(stderr, "panwrap: Detected GPU ID %x\n", product_id);
                       /* based on mali_kbase_gpu_id.h and mali_kbase_hw.c */
		       if (product_id >> 12 == 6 && product_id != 0x6956 /* T60x */)
                               bifrost = true;
                       if (product_id >> 12 == 7)
                               bifrost = true;
                }
       }
#endif

	UNLOCK();
	return ret;
}

static inline void *panwrap_mmap_wrap(mmap_func *func,
				      void *addr, size_t length, int prot,
				      int flags, int fd, loff_t offset)
{
	void *ret;

//	guess_mali_fd(fd);

	if (!mali_fd || fd != mali_fd)
		return func(addr, length, prot, flags, fd, offset);

	LOCK();
	ret = func(addr, length, prot, flags, fd, offset);

	switch (offset) { /* offset == gpu_va */
	case MALI_MEM_MAP_TRACKING_HANDLE:
		break;
	default:
		panwrap_track_mmap(offset, ret, length, prot, flags);
		break;
	}

	UNLOCK();
	return ret;
}

void *mmap64(void *addr, size_t length, int prot, int flags, int fd,
	     loff_t offset)
{
	PROLOG(mmap64);

	return panwrap_mmap_wrap(orig_mmap64, addr, length, prot, flags, fd,
				 offset);
}

//#ifdef IS_MMAP64_SEPERATE_SYMBOL
void *mmap(void *addr, size_t length, int prot, int flags, int fd, off_t offset)
{
#ifdef __LP64__
	PROLOG(mmap);

	return panwrap_mmap_wrap(orig_mmap, addr, length, prot, flags, fd,
				 offset);
#else
	return mmap64(addr, length, prot, flags, fd, (loff_t) offset);
#endif
}
//#endif
