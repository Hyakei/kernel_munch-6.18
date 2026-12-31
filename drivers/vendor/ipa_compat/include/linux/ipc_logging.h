/* SPDX-License-Identifier: GPL-2.0-only */
/* munch IPA3 stage 2B: no-op ipc_logging shim. */
#ifndef _MUNCH_IPA_COMPAT_IPC_LOGGING_H
#define _MUNCH_IPA_COMPAT_IPC_LOGGING_H
#include <linux/sprintf.h>
#include <linux/types.h>
static inline void *ipc_log_context_create(int max_num_pages, const char *mod_name,
					   uint32_t user_version)
{
	(void)max_num_pages; (void)mod_name; (void)user_version;
	static unsigned char dummy_ctx;
	return &dummy_ctx; /* non-NULL dummy: callers only test truthiness */
}
static inline void ipc_log_context_destroy(void *ilctxt) { (void)ilctxt; }
static inline void ipc_log_string(void *ilctxt, const char *fmt, ...)
{
	(void)ilctxt; (void)fmt;
}
#endif
