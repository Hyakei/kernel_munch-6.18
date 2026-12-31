/* SPDX-License-Identifier: GPL-2.0-only */
/* munch IPA3 stage 2B: MHI misc surface used only by ipa_mpm.c.
 * Doorbell getters are implemented in drivers/vendor/sdx55 (option B:
 * offsets saved at init, base_addr + off). start/stop map to the
 * sdx55 resume/pause semantics (the pin's own <5.10 path). */
#ifndef _MUNCH_IPA_COMPAT_MHI_MISC_H
#define _MUNCH_IPA_COMPAT_MHI_MISC_H
#include <linux/types.h>
struct mhi_device;
int sdx55_mhi_get_channel_db_base(struct mhi_device *mhi_dev, phys_addr_t *value);
int sdx55_mhi_get_event_ring_db_base(struct mhi_device *mhi_dev, phys_addr_t *value);
int sdx55_mhi_resume_transfer(struct mhi_device *mhi_dev);
int sdx55_mhi_pause_transfer(struct mhi_device *mhi_dev);
#define mhi_get_channel_db_base sdx55_mhi_get_channel_db_base
#define mhi_get_event_ring_db_base sdx55_mhi_get_event_ring_db_base
#define mhi_start_transfer sdx55_mhi_resume_transfer
#define mhi_stop_transfer sdx55_mhi_pause_transfer
#endif
