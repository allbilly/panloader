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

static int mali_fd = 0;
static LIST_HEAD(allocations);
static LIST_HEAD(mmaps);

#define LOCK()   pthread_mutex_lock(&l);
#define UNLOCK() pthread_mutex_unlock(&l)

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

	mali_ptr alloc_va_pages = 0;

	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_MEM_ALLOC)) {
		union mali_ioctl_mem_alloc *args = ptr;

#ifdef dvalin
		args->in.flags |= MALI_MEM_PROT_CPU_RD;
		args->in.flags |= MALI_MEM_PROT_CPU_WR;
		//args->in.flags &= ~(MALI_MEM_DONT_NEED | MALI_MEM_COHERENT_LOCAL | MALI_MEM_CACHED_CPU);
		//args->in.flags |= MALI_MEM_COHERENT_SYSTEM | MALI_MEM_COHERENT_SYSTEM_REQUIRED;

		alloc_va_pages = args->in.va_pages;
#else
		alloc_va_pages = args->inout.va_pages;
#endif
	}

	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_JOB_SUBMIT)) {
		const struct mali_ioctl_job_submit *js = ptr;
		if (sizeof(struct mali_jd_atom) == js->stride) {
			struct mali_jd_atom *atoms = js->addr;

			for (unsigned i = 0; i < js->nr_atoms; ++i) {
				printf("Atom %u\n", i);
				printf("seq_nr = %" PRIx64 "\n", atoms[i].seq_nr);
				printf("jc = %" PRIx64 "\n", atoms[i].jc);
				printf("udata[0] = %" PRIx64 "\n", atoms[i].udata.blob[0]);
				printf("udata[1] = %" PRIx64 "\n", atoms[i].udata.blob[1]);
				printf("nr_ext_res = %" PRIx16 "\n", atoms[i].nr_ext_res);
				printf("jit_id[0] = %" PRIx16 "\n", atoms[i].jit_id[0]);
				printf("jit_id[1] = %" PRIx16 "\n", atoms[i].jit_id[1]);
				for (unsigned j = 0; j < 2; ++j) {
					printf("pre_dep[%u].atom = %" PRIx8 "\n", j, atoms[i].pre_dep[j].atom_id);
					printf("pre_dep[%u].type = %" PRIx8 "\n", j, atoms[i].pre_dep[j].dependency_type);
				}
				printf("atom = %" PRIx8 "\n", atoms[i].atom_number);
				printf("prio = %" PRIx8 "\n", atoms[i].prio);
				printf("device_nr = %" PRIx8 "\n", atoms[i].device_nr);
				printf("jobslot = %" PRIx8 "\n", atoms[i].jobslot);
				printf("core_req = %" PRIx32 "\n", atoms[i].core_req);
				printf("renderpass_id = %" PRIx8 "\n", atoms[i].renderpass_id);
				printf("\n");

				printf("core req %X\n", atoms[i].core_req);
				if (atoms[i].core_req == 0x209) 
					pandecode_jit_alloc(atoms[i].jc, atoms[i].nr_ext_res);
				else if (atoms[i].core_req & MALI_JD_REQ_SOFT_JOB)
					printf("soft job %X\n", atoms[i].core_req);
				else
					pandecode_jc_v9(atoms[i].jc, product_id);
			}
		} else if (sizeof(struct mali_jd_atom_v2) == js->stride) {
			struct mali_jd_atom_v2 *atoms = js->addr;

			for (unsigned i = 0; i < js->nr_atoms; ++i) {
				printf("Atom %u\n", i);
				printf("jc = %" PRIx64 "\n", atoms[i].jc);
				printf("udata[0] = %" PRIx64 "\n", atoms[i].udata.blob[0]);
				printf("udata[1] = %" PRIx64 "\n", atoms[i].udata.blob[1]);
				printf("nr_ext_res = %" PRIx16 "\n", atoms[i].nr_ext_res);
				printf("jit_id[0] = %" PRIx16 "\n", atoms[i].jit_id[0]);
				printf("jit_id[1] = %" PRIx16 "\n", atoms[i].jit_id[1]);
				for (unsigned j = 0; j < 2; ++j) {
					printf("pre_dep[%u].atom = %" PRIx8 "\n", j, atoms[i].pre_dep[j].atom_id);
					printf("pre_dep[%u].type = %" PRIx8 "\n", j, atoms[i].pre_dep[j].dependency_type);
				}
				printf("atom = %" PRIx8 "\n", atoms[i].atom_number);
				printf("prio = %" PRIx8 "\n", atoms[i].prio);
				printf("device_nr = %" PRIx8 "\n", atoms[i].device_nr);
				printf("jobslot = %" PRIx8 "\n", atoms[i].jobslot);
				printf("core_req = %" PRIx32 "\n", atoms[i].core_req);
				printf("renderpass_id = %" PRIx8 "\n", atoms[i].renderpass_id);
				printf("\n");

				if (atoms[i].core_req == 0x209) 
					pandecode_jit_alloc(atoms[i].jc, atoms[i].nr_ext_res);
				else if (atoms[i].core_req & MALI_JD_REQ_SOFT_JOB)
					printf("soft job %X\n", atoms[i].core_req);
				else
					pandecode_jc_v9(atoms[i].jc, product_id);
			}
		} else {
			printf("[WRAP] bad atom stride, got %u\n", js->stride);
		}
	}





	ret = orig_ioctl(fd, request, ptr);


#if 0
	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_JOB_SUBMIT)) {
		usleep(1000);
		const struct mali_ioctl_job_submit *js = ptr;
		if (sizeof(struct mali_jd_atom) == js->stride) {
			struct mali_jd_atom *atoms = js->addr;

			for (unsigned i = 0; i < js->nr_atoms; ++i) {
				printf("core req %X\n", atoms[i].core_req);
				if (atoms[i].core_req & MALI_JD_REQ_SOFT_JOB)
					printf("soft job %X\n", atoms[i].core_req);
				else
					pandecode_jc_v9(atoms[i].jc, product_id);
			}

			if (getenv("VALHALL_DUMP"))
				pandecode_dump_mappings();
		} else if (sizeof(struct mali_jd_atom_v2) == js->stride) {
			struct mali_jd_atom_v2 *atoms = js->addr;

			for (unsigned i = 0; i < js->nr_atoms; ++i) {
				printf("core req %X\n", atoms[i].core_req);
				if (atoms[i].core_req & MALI_JD_REQ_SOFT_JOB)
					printf("soft job %X\n", atoms[i].core_req);
				else
					pandecode_jc_v9(atoms[i].jc, product_id);
			}

			if (getenv("VALHALL_DUMP"))
				pandecode_dump_mappings();
		} else {
			printf("[WRAP] bad atom stride, got %u\n", js->stride);
		}
	}
#endif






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

       if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_GET_VERSION)) {
	       const struct mali_ioctl_get_version *dump = ptr;
	       fprintf(stderr, "panwrap: Detected kbase version %d.%d\n", dump->major, dump->minor);
       }

#if 0
	if (IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_JOB_SUBMIT)) {
		const struct mali_ioctl_job_submit *js = ptr;
		if (sizeof(struct mali_jd_atom) == js->stride) {
			struct mali_jd_atom *atoms = js->addr;

			for (unsigned i = 0; i < js->nr_atoms; ++i) {
				if (atoms[i].core_req & MALI_JD_REQ_SOFT_JOB)
					printf("soft job %X\n", atoms[i].core_req);
				else
					pandecode_jc_v9(atoms[i].jc, product_id);
			}

			if (getenv("VALHALL_DUMP"))
				pandecode_dump_mappings();
		} else if (sizeof(struct mali_jd_atom_v2) == js->stride) {
			struct mali_jd_atom_v2 *atoms = js->addr;

			for (unsigned i = 0; i < js->nr_atoms; ++i) {
				if (atoms[i].core_req & MALI_JD_REQ_SOFT_JOB)
					printf("soft job %X\n", atoms[i].core_req);
				else
					pandecode_jc_v9(atoms[i].jc, product_id);
			}

			if (getenv("VALHALL_DUMP"))
				pandecode_dump_mappings();
		} else {
			printf("[WRAP] bad atom stride, got %u\n", js->stride);
			printf("%u, %u\n", sizeof(struct mali_jd_atom), sizeof(struct mali_jd_atom_v2));
		}
	}

#endif


		if (getenv("VALHALL_POST_DUMP") && IOCTL_CASE(request) == IOCTL_CASE(MALI_IOCTL_JOB_SUBMIT))
			 pandecode_dump_mappings();

	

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

int munmap(void *addr, size_t len)
{
	/* Stub */
}
//#endif
