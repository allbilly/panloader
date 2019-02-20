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
#include <config.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <stdbool.h>
#include <stdarg.h>
#include <list.h>
#include <memory.h>

#include <mali-ioctl.h>
#include <panloader-util.h>
#include "panwrap.h"
#include "panwrap-mmap.h"
#ifdef HAVE_LINUX_MMAN_H
#include <linux/mman.h>
#endif

static LIST_HEAD(allocations);
static LIST_HEAD(mmaps);

extern char *log_base;

void replay_memory()
{
	struct panwrap_mapped_memory *pos;

	list_for_each_entry(pos, &mmaps, node) {
		/* If we don't have write access, no replay */
		if (!(pos->flags & MALI_MEM_PROT_CPU_WR)) continue;
		if (pos->flags & MALI_MEM_GROW_ON_GPF) continue;

		/* Dump to file */
		char filename[128];
		snprintf(filename, 128, "%s/%s.bin", log_base, pos->name);
		FILE *fp = fopen(filename, "wb");
		fwrite(pos->addr, 1, pos->length, fp);
		fclose(fp);
	}
}

void panwrap_track_allocation(mali_ptr addr, int flags, int number, size_t length)
{
	struct panwrap_allocated_memory *mem = malloc(sizeof(*mem));

	list_init(&mem->node);
	mem->gpu_va = addr;
	mem->flags = flags;
	mem->allocation_number = number;
	mem->length = length;

	list_add(&mem->node, &allocations);

	/* XXX: Hacky workaround for cz's board */
	if (mem->gpu_va >> 28 == 0xb)
		panwrap_track_mmap(addr, (void *) (uintptr_t) addr, length, PROT_READ | PROT_WRITE, MAP_SHARED);
}

extern FILE * log_output;

void panwrap_track_mmap(mali_ptr gpu_va, void *addr, size_t length,
			int prot, int flags)
{
	struct panwrap_mapped_memory *mapped_mem = NULL;
	struct panwrap_allocated_memory *pos, *mem = NULL;

	/* Find the pending unmapped allocation for the memory */
	list_for_each_entry(pos, &allocations, node) {
		if (pos->gpu_va == gpu_va) {
			mem = pos;
			break;
		}
	}
	if (!mem) {
		printf("// Untracked...\n");
		return;
	}

	mapped_mem = malloc(sizeof(*mapped_mem));
	list_init(&mapped_mem->node);

	/* Try not to break other systems... there are so many configurations
	 * of userspaces/kernels/architectures and none of them are compatible,
	 * ugh. */

#define MEM_COOKIE_VA 0x41000

	if (mem->flags & MALI_MEM_SAME_VA && gpu_va == MEM_COOKIE_VA) {
		mapped_mem->gpu_va = (mali_ptr) (uintptr_t) addr;
	} else { 
		mapped_mem->gpu_va = gpu_va;
	}

	mapped_mem->length = length;
	mapped_mem->addr = addr;
	mapped_mem->prot = prot;
	mapped_mem->flags = mem->flags;
	mapped_mem->allocation_number = mem->allocation_number;

	list_add(&mapped_mem->node, &mmaps);

	list_del(&mem->node);
	free(mem);

	/* Generate somewhat semantic name for the region */
	snprintf(mapped_mem->name, sizeof(mapped_mem->name),
			"%s_%d",
			mem->flags & MALI_MEM_PROT_GPU_EX ? "shader" : "memory",
			mapped_mem->allocation_number);

	/* Track it */
	fprintf(log_output, "MMAP %" PRIx64"  %s.bin\n", mapped_mem->gpu_va, mapped_mem->name);
}

void panwrap_track_munmap(void *addr)
{
	struct panwrap_mapped_memory *mapped_mem =
		panwrap_find_mapped_mem(addr);

	if (!mapped_mem) {
		printf("// Unknown mmap %p unmapped\n", addr);
		return;
	}

	list_del(&mapped_mem->node);

	free(mapped_mem);
}

struct panwrap_mapped_memory *panwrap_find_mapped_mem(void *addr)
{
	struct panwrap_mapped_memory *pos;

	list_for_each_entry(pos, &mmaps, node) {
		if (pos->addr == addr)
			return pos;
	}

	return NULL;
}

struct panwrap_mapped_memory *panwrap_find_mapped_mem_containing(void *addr)
{
	struct panwrap_mapped_memory *pos;

	list_for_each_entry(pos, &mmaps, node) {
		if (addr >= pos->addr && addr < pos->addr + pos->length)
			return pos;
	}

	return NULL;
}

struct panwrap_mapped_memory *panwrap_find_mapped_gpu_mem(mali_ptr addr)
{
	struct panwrap_mapped_memory *pos;

	list_for_each_entry(pos, &mmaps, node) {
		if (pos->gpu_va == addr)
			return pos;
	}

	return NULL;
}

struct panwrap_mapped_memory *panwrap_find_mapped_gpu_mem_containing(mali_ptr addr)
{
	struct panwrap_mapped_memory *pos;

	list_for_each_entry(pos, &mmaps, node) {
		if (addr >= pos->gpu_va && addr < pos->gpu_va + pos->length)
			return pos;
	}

	return NULL;
}
