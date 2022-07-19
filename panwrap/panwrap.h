/*
 * © Copyright 2017-2018 The Panfrost Community
 *
 * This program is free software and is provided to you under the terms of the
 * GNU General Public License version 2 as published by the Free Software
 * Foundation, and any use by you of this program is subject to the terms
 * of such GNU license.
 *
 * A copy of the license is included with the program, and can also be obtained
 * from Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 *
 */

#ifndef __WRAP_H__
#define __WRAP_H__

#include <dlfcn.h>
#include <stdbool.h>
#include <panloader-util.h>
#include <time.h>
#include "panwrap-mmap.h"
#include "panwrap-user-page.h"

#define PROLOG(func) 					\
	static typeof(func) *orig_##func = NULL;	\
	if (!orig_##func)				\
		orig_##func = __rd_dlsym_helper(#func);	\

void * __rd_dlsym_helper(const char *name);

void panwrap_event_ioctl(void);
void panwrap_kick_ioctl(mali_ptr va);

#endif /* __WRAP_H__ */
