/* SPDX-License-Identifier: GPL-2.0-only */
/* munch IPA3 stage 2B: safe QMP stub for ipa_pc_qmp_enable().
 * mbox_request_channel() on a NULL-named client fails cleanly in
 * that caller (IS_ERR check), so power-collapse voting stays off
 * until a real AOP QMP channel is wired in a later stage. */
#ifndef _MUNCH_IPA_COMPAT_MAILBOX_QMP_H
#define _MUNCH_IPA_COMPAT_MAILBOX_QMP_H
#include <linux/types.h>
struct qmp_pkt {
	size_t size;
	void *data;
};
#endif
