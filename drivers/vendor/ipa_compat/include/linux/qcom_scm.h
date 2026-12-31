/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MUNCH_IPA_COMPAT_QCOM_SCM_H
#define _MUNCH_IPA_COMPAT_QCOM_SCM_H
#include <linux/firmware/qcom/qcom_scm.h>
#endif
/* Downstream-only SCM helpers used by ipa.c; no mainline
 * qcom_scm.h declaration. Implementation is a later stage
 * (link will tell us); do not stub silently here. */
int qcom_scm_mem_protect_region_id(phys_addr_t addr, size_t size);
int qcom_scm_get_sec_dump_state(u32 *dump_state);
