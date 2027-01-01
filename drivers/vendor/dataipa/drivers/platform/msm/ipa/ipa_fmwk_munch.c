// SPDX-License-Identifier: GPL-2.0-only
/*
 * IPA framework dispatch for the munch vendor IPA3 port.
 *
 * Downstream, ipa_fmwk.ko (outside the dataipa pin) owns the
 * public ipa_* API and dispatches to ops registered by ipam and
 * the ipa_clients modules. The pin does not contain it, so this
 * file provides the same registration + dispatch in-tree.
 * Client modules that are not built (wdi3/eth/usb/wigig/gsb/
 * uc_offload/mhi clients) simply never register; their public
 * wrappers then fail with -ENODEV/false, matching downstream
 * behaviour before client registration.
 */
#include <linux/barrier.h>
#include <linux/errno.h>
#include <linux/export.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/arm-smccc.h>
#include <linux/ipa.h>
#include <linux/ipa_fmwk.h>
#include <linux/qcom_scm.h>
static struct ipa_core_data ipa_fmwk_core;
static bool ipa_fmwk_core_ready;
static struct ipa_usb_data ipa_fmwk_usb;
static bool ipa_fmwk_usb_ready;
static struct ipa_wdi3_data ipa_fmwk_wdi3;
static bool ipa_fmwk_wdi3_ready;
static struct ipa_qdss_data ipa_fmwk_qdss;
static bool ipa_fmwk_qdss_ready;
static struct ipa_gsb_data ipa_fmwk_gsb;
static bool ipa_fmwk_gsb_ready;
static struct ipa_uc_offload_data ipa_fmwk_uc_offload;
static bool ipa_fmwk_uc_offload_ready;
static struct ipa_mhi_data ipa_fmwk_mhi;
static bool ipa_fmwk_mhi_ready;
static struct ipa_wigig_data ipa_fmwk_wigig;
static bool ipa_fmwk_wigig_ready;
static struct ipa_eth_data ipa_fmwk_eth;
static bool ipa_fmwk_eth_ready;

static DEFINE_MUTEX(ipa_fmwk_lock);

struct ipa_ready_cb_entry {
	struct list_head node;
	void (*cb)(void *user_data);
	void *user_data;
};
static LIST_HEAD(ipa_ready_cbs);

int ipa_register_ipa_ready_cb(void (*ipa_ready_cb)(void *user_data),
			      void *user_data)
{
	struct ipa_ready_cb_entry *entry;

	mutex_lock(&ipa_fmwk_lock);
	if (ipa_fmwk_core_ready) {
		mutex_unlock(&ipa_fmwk_lock);
		return -EEXIST;
	}
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry) {
		mutex_unlock(&ipa_fmwk_lock);
		return -ENOMEM;
	}
	entry->cb = ipa_ready_cb;
	entry->user_data = user_data;
	list_add_tail(&entry->node, &ipa_ready_cbs);
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_register_ipa_ready_cb);

bool ipa_is_ready(void)
{
	return ipa_fmwk_core_ready;
}
EXPORT_SYMBOL(ipa_is_ready);

int ipa_fmwk_register_ipa(const struct ipa_core_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_core = *in;
	smp_wmb();
	ipa_fmwk_core_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	/* invoke pending ready callbacks outside the lock */
	{
		struct ipa_ready_cb_entry *entry, *tmp;
		LIST_HEAD(cbs);

		mutex_lock(&ipa_fmwk_lock);
		list_splice_init(&ipa_ready_cbs, &cbs);
		mutex_unlock(&ipa_fmwk_lock);
		list_for_each_entry_safe(entry, tmp, &cbs, node) {
			entry->cb(entry->user_data);
			kfree(entry);
		}
	}

	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa);

int ipa_fmwk_register_ipa_usb(const struct ipa_usb_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_usb = *in;
	smp_wmb();
	ipa_fmwk_usb_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_usb);

int ipa_fmwk_register_ipa_wdi3(const struct ipa_wdi3_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_wdi3 = *in;
	smp_wmb();
	ipa_fmwk_wdi3_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_wdi3);

int ipa_fmwk_register_ipa_qdss(const struct ipa_qdss_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_qdss = *in;
	smp_wmb();
	ipa_fmwk_qdss_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_qdss);

int ipa_fmwk_register_gsb(const struct ipa_gsb_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_gsb = *in;
	smp_wmb();
	ipa_fmwk_gsb_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_gsb);

int ipa_fmwk_register_uc_offload(const struct ipa_uc_offload_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_uc_offload = *in;
	smp_wmb();
	ipa_fmwk_uc_offload_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_uc_offload);

int ipa_fmwk_register_ipa_mhi(const struct ipa_mhi_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_mhi = *in;
	smp_wmb();
	ipa_fmwk_mhi_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_mhi);

int ipa_fmwk_register_ipa_wigig(const struct ipa_wigig_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_wigig = *in;
	smp_wmb();
	ipa_fmwk_wigig_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_wigig);

int ipa_fmwk_register_ipa_eth(const struct ipa_eth_data *in)
{
	if (!in)
		return -EINVAL;
	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_eth = *in;
	smp_wmb();
	ipa_fmwk_eth_ready = true;
	mutex_unlock(&ipa_fmwk_lock);
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_eth);

int ipa_tx_dp(enum ipa_client_type dst, struct sk_buff *skb, struct ipa_tx_meta *metadata)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_tx_dp)
		return -ENODEV;
	return ipa_fmwk_core.ipa_tx_dp(dst, skb, metadata);
}
EXPORT_SYMBOL(ipa_tx_dp);

enum ipa_hw_type ipa_get_hw_type(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_hw_type)
		return (enum ipa_hw_type)0;
	return ipa_fmwk_core.ipa_get_hw_type();
}
EXPORT_SYMBOL(ipa_get_hw_type);

int ipa_get_smmu_params(struct ipa_smmu_in_params *in, struct ipa_smmu_out_params *out)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_smmu_params)
		return -ENODEV;
	return ipa_fmwk_core.ipa_get_smmu_params(in, out);
}
EXPORT_SYMBOL(ipa_get_smmu_params);

int ipa_is_vlan_mode(enum ipa_vlan_ifaces iface, bool *res)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_is_vlan_mode)
		return -ENODEV;
	return ipa_fmwk_core.ipa_is_vlan_mode(iface, res);
}
EXPORT_SYMBOL(ipa_is_vlan_mode);

bool ipa_get_lan_rx_napi(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_lan_rx_napi)
		return false;
	return ipa_fmwk_core.ipa_get_lan_rx_napi();
}
EXPORT_SYMBOL(ipa_get_lan_rx_napi);

int ipa_dma_init(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_dma_init)
		return -ENODEV;
	return ipa_fmwk_core.ipa_dma_init();
}
EXPORT_SYMBOL(ipa_dma_init);

int ipa_dma_enable(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_dma_enable)
		return -ENODEV;
	return ipa_fmwk_core.ipa_dma_enable();
}
EXPORT_SYMBOL(ipa_dma_enable);

int ipa_dma_disable(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_dma_disable)
		return -ENODEV;
	return ipa_fmwk_core.ipa_dma_disable();
}
EXPORT_SYMBOL(ipa_dma_disable);

int ipa_dma_sync_memcpy(u64 dest, u64 src, int len)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_dma_sync_memcpy)
		return -ENODEV;
	return ipa_fmwk_core.ipa_dma_sync_memcpy(dest, src, len);
}
EXPORT_SYMBOL(ipa_dma_sync_memcpy);

int ipa_dma_async_memcpy(u64 dest, u64 src, int len, void (*user_cb)(void *user1), void *user_param)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_dma_async_memcpy)
		return -ENODEV;
	return ipa_fmwk_core.ipa_dma_async_memcpy(dest, src, len, user_cb, user_param);
}
EXPORT_SYMBOL(ipa_dma_async_memcpy);

void ipa_dma_destroy(void)
{
	if (ipa_fmwk_core_ready && ipa_fmwk_core.ipa_dma_destroy)
		ipa_fmwk_core.ipa_dma_destroy();
}
EXPORT_SYMBOL(ipa_dma_destroy);

int ipa_get_ep_mapping(enum ipa_client_type client)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_ep_mapping)
		return -ENODEV;
	return ipa_fmwk_core.ipa_get_ep_mapping(client);
}
EXPORT_SYMBOL(ipa_get_ep_mapping);

int ipa_send_msg(struct ipa_msg_meta *metadata, void *buff, ipa_msg_free_fn callback)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_send_msg)
		return -ENODEV;
	return ipa_fmwk_core.ipa_send_msg(metadata, buff, callback);
}
EXPORT_SYMBOL(ipa_send_msg);

void ipa_free_skb(struct ipa_rx_data *data)
{
	if (ipa_fmwk_core_ready && ipa_fmwk_core.ipa_free_skb)
		ipa_fmwk_core.ipa_free_skb(data);
}
EXPORT_SYMBOL(ipa_free_skb);

int ipa_setup_sys_pipe(struct ipa_sys_connect_params *sys_in, u32 *clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_setup_sys_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_setup_sys_pipe(sys_in, clnt_hdl);
}
EXPORT_SYMBOL(ipa_setup_sys_pipe);

int ipa_teardown_sys_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_teardown_sys_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_teardown_sys_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_teardown_sys_pipe);

int ipa_get_wdi_stats(struct IpaHwStatsWDIInfoData_t *stats)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_wdi_stats)
		return -ENODEV;
	return ipa_fmwk_core.ipa_get_wdi_stats(stats);
}
EXPORT_SYMBOL(ipa_get_wdi_stats);

int ipa_uc_bw_monitor(struct ipa_wdi_bw_info *info)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_uc_bw_monitor)
		return -ENODEV;
	return ipa_fmwk_core.ipa_uc_bw_monitor(info);
}
EXPORT_SYMBOL(ipa_uc_bw_monitor);

int ipa_broadcast_wdi_quota_reach_ind(uint32_t fid, uint64_t num_bytes)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_broadcast_wdi_quota_reach_ind)
		return -ENODEV;
	return ipa_fmwk_core.ipa_broadcast_wdi_quota_reach_ind(fid, num_bytes);
}
EXPORT_SYMBOL(ipa_broadcast_wdi_quota_reach_ind);

int ipa_uc_wdi_get_dbpa(struct ipa_wdi_db_params *out)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_uc_wdi_get_dbpa)
		return -ENODEV;
	return ipa_fmwk_core.ipa_uc_wdi_get_dbpa(out);
}
EXPORT_SYMBOL(ipa_uc_wdi_get_dbpa);

int ipa_cfg_ep_ctrl(u32 clnt_hdl, const struct ipa_ep_cfg_ctrl *ep_ctrl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_cfg_ep_ctrl)
		return -ENODEV;
	return ipa_fmwk_core.ipa_cfg_ep_ctrl(clnt_hdl, ep_ctrl);
}
EXPORT_SYMBOL(ipa_cfg_ep_ctrl);

int ipa_add_rt_rule(struct ipa_ioc_add_rt_rule *rules)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_add_rt_rule)
		return -ENODEV;
	return ipa_fmwk_core.ipa_add_rt_rule(rules);
}
EXPORT_SYMBOL(ipa_add_rt_rule);

int ipa_put_rt_tbl(u32 rt_tbl_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_put_rt_tbl)
		return -ENODEV;
	return ipa_fmwk_core.ipa_put_rt_tbl(rt_tbl_hdl);
}
EXPORT_SYMBOL(ipa_put_rt_tbl);

int ipa_register_intf(const char *name, const struct ipa_tx_intf *tx, const struct ipa_rx_intf *rx)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_register_intf)
		return -ENODEV;
	return ipa_fmwk_core.ipa_register_intf(name, tx, rx);
}
EXPORT_SYMBOL(ipa_register_intf);

int ipa_set_aggr_mode(enum ipa_aggr_mode mode)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_set_aggr_mode)
		return -ENODEV;
	return ipa_fmwk_core.ipa_set_aggr_mode(mode);
}
EXPORT_SYMBOL(ipa_set_aggr_mode);

int ipa_set_qcncm_ndp_sig(char sig[3])
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_set_qcncm_ndp_sig)
		return -ENODEV;
	return ipa_fmwk_core.ipa_set_qcncm_ndp_sig(sig);
}
EXPORT_SYMBOL(ipa_set_qcncm_ndp_sig);

int ipa_set_single_ndp_per_mbim(bool enable)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_set_single_ndp_per_mbim)
		return -ENODEV;
	return ipa_fmwk_core.ipa_set_single_ndp_per_mbim(enable);
}
EXPORT_SYMBOL(ipa_set_single_ndp_per_mbim);

int ipa_add_interrupt_handler(enum ipa_irq_type interrupt, ipa_irq_handler_t handler, bool deferred_flag, void *private_data)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_add_interrupt_handler)
		return -ENODEV;
	return ipa_fmwk_core.ipa_add_interrupt_handler(interrupt, handler, deferred_flag, private_data);
}
EXPORT_SYMBOL(ipa_add_interrupt_handler);

int ipa_restore_suspend_handler(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_restore_suspend_handler)
		return -ENODEV;
	return ipa_fmwk_core.ipa_restore_suspend_handler();
}
EXPORT_SYMBOL(ipa_restore_suspend_handler);

const struct ipa_gsi_ep_config * ipa_get_gsi_ep_info(enum ipa_client_type client)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_gsi_ep_info)
		return NULL;
	return ipa_fmwk_core.ipa_get_gsi_ep_info(client);
}
EXPORT_SYMBOL(ipa_get_gsi_ep_info);

int ipa_stop_gsi_channel(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_stop_gsi_channel)
		return -ENODEV;
	return ipa_fmwk_core.ipa_stop_gsi_channel(clnt_hdl);
}
EXPORT_SYMBOL(ipa_stop_gsi_channel);

int ipa_rmnet_ctl_xmit(struct sk_buff *skb)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_rmnet_ctl_xmit)
		return -ENODEV;
	return ipa_fmwk_core.ipa_rmnet_ctl_xmit(skb);
}
EXPORT_SYMBOL(ipa_rmnet_ctl_xmit);

int ipa_register_rmnet_ctl_cb(void (*ipa_rmnet_ctl_ready_cb)(void *user_data1), void *user_data1, void (*ipa_rmnet_ctl_stop_cb)(void *user_data2), void *user_data2, void (*ipa_rmnet_ctl_rx_notify_cb)( void *user_data3, void *rx_data), void *user_data3)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_register_rmnet_ctl_cb)
		return -ENODEV;
	return ipa_fmwk_core.ipa_register_rmnet_ctl_cb(ipa_rmnet_ctl_ready_cb, user_data1, ipa_rmnet_ctl_stop_cb, user_data2, ipa_rmnet_ctl_rx_notify_cb, user_data3);
}
EXPORT_SYMBOL(ipa_register_rmnet_ctl_cb);

int ipa_unregister_rmnet_ctl_cb(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_unregister_rmnet_ctl_cb)
		return -ENODEV;
	return ipa_fmwk_core.ipa_unregister_rmnet_ctl_cb();
}
EXPORT_SYMBOL(ipa_unregister_rmnet_ctl_cb);

int ipa_add_hdr(struct ipa_ioc_add_hdr *hdrs)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_add_hdr)
		return -ENODEV;
	return ipa_fmwk_core.ipa_add_hdr(hdrs);
}
EXPORT_SYMBOL(ipa_add_hdr);

int ipa_del_hdr(struct ipa_ioc_del_hdr *hdls)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_del_hdr)
		return -ENODEV;
	return ipa_fmwk_core.ipa_del_hdr(hdls);
}
EXPORT_SYMBOL(ipa_del_hdr);

int ipa_get_hdr(struct ipa_ioc_get_hdr *lookup)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_hdr)
		return -ENODEV;
	return ipa_fmwk_core.ipa_get_hdr(lookup);
}
EXPORT_SYMBOL(ipa_get_hdr);

int ipa_deregister_intf(const char *name)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_deregister_intf)
		return -ENODEV;
	return ipa_fmwk_core.ipa_deregister_intf(name);
}
EXPORT_SYMBOL(ipa_deregister_intf);

int ipa_enable_wdi_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_enable_wdi_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_enable_wdi_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_enable_wdi_pipe);

int ipa_disable_wdi_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_disable_wdi_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_disable_wdi_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_disable_wdi_pipe);

int ipa_resume_wdi_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_resume_wdi_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_resume_wdi_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_resume_wdi_pipe);

int ipa_suspend_wdi_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_suspend_wdi_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_suspend_wdi_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_suspend_wdi_pipe);

int ipa_connect_wdi_pipe(struct ipa_wdi_in_params *in, struct ipa_wdi_out_params *out)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_connect_wdi_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_connect_wdi_pipe(in, out);
}
EXPORT_SYMBOL(ipa_connect_wdi_pipe);

int ipa_disconnect_wdi_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_disconnect_wdi_pipe)
		return -ENODEV;
	return ipa_fmwk_core.ipa_disconnect_wdi_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_disconnect_wdi_pipe);



int ipa_rmnet_ll_xmit(struct sk_buff *skb)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_rmnet_ll_xmit)
		return -ENODEV;
	return ipa_fmwk_core.ipa_rmnet_ll_xmit(skb);
}
EXPORT_SYMBOL(ipa_rmnet_ll_xmit);

int ipa_register_rmnet_ll_cb(void (*ipa_rmnet_ll_ready_cb)(void *user_data1), void *user_data1, void (*ipa_rmnet_ll_stop_cb)(void *user_data2), void *user_data2, void (*ipa_rmnet_ll_rx_notify_cb)( void *user_data3, void *rx_data), void *user_data3)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_register_rmnet_ll_cb)
		return -ENODEV;
	return ipa_fmwk_core.ipa_register_rmnet_ll_cb(ipa_rmnet_ll_ready_cb, user_data1, ipa_rmnet_ll_stop_cb, user_data2, ipa_rmnet_ll_rx_notify_cb, user_data3);
}
EXPORT_SYMBOL(ipa_register_rmnet_ll_cb);

int ipa_unregister_rmnet_ll_cb(void)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_unregister_rmnet_ll_cb)
		return -ENODEV;
	return ipa_fmwk_core.ipa_unregister_rmnet_ll_cb();
}
EXPORT_SYMBOL(ipa_unregister_rmnet_ll_cb);

int ipa_register_notifier(void *fn_ptr)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_register_notifier)
		return -ENODEV;
	return ipa_fmwk_core.ipa_register_notifier(fn_ptr);
}
EXPORT_SYMBOL(ipa_register_notifier);

int ipa_unregister_notifier(void *fn_ptr)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_unregister_notifier)
		return -ENODEV;
	return ipa_fmwk_core.ipa_unregister_notifier(fn_ptr);
}
EXPORT_SYMBOL(ipa_unregister_notifier);

int ipa_get_default_aggr_time_limit(enum ipa_client_type client, u32 *default_aggr_time_limit)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_get_default_aggr_time_limit)
		return -ENODEV;
	return ipa_fmwk_core.ipa_get_default_aggr_time_limit(client, default_aggr_time_limit);
}
EXPORT_SYMBOL(ipa_get_default_aggr_time_limit);

int ipa_add_socksv5_conn(struct ipa_socksv5_info *info)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_add_socksv5_conn)
		return -ENODEV;
	return ipa_fmwk_core.ipa_add_socksv5_conn(info);
}
EXPORT_SYMBOL(ipa_add_socksv5_conn);

int ipa_del_socksv5_conn(uint32_t handle)
{
	if (!ipa_fmwk_core_ready || !ipa_fmwk_core.ipa_del_socksv5_conn)
		return -ENODEV;
	return ipa_fmwk_core.ipa_del_socksv5_conn(handle);
}
EXPORT_SYMBOL(ipa_del_socksv5_conn);

int ipa_usb_init_teth_prot(enum ipa_usb_teth_prot teth_prot, struct ipa_usb_teth_params *teth_params, int (*ipa_usb_notify_cb)(enum ipa_usb_notify_event, void *), void *user_data)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_init_teth_prot)
		return -ENODEV;
	return ipa_fmwk_usb.ipa_usb_init_teth_prot(teth_prot, teth_params, ipa_usb_notify_cb, user_data);
}
EXPORT_SYMBOL(ipa_usb_init_teth_prot);

int ipa_usb_xdci_connect(struct ipa_usb_xdci_chan_params *ul_chan_params, struct ipa_usb_xdci_chan_params *dl_chan_params, struct ipa_req_chan_out_params *ul_out_params, struct ipa_req_chan_out_params *dl_out_params, struct ipa_usb_xdci_connect_params *connect_params)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_xdci_connect)
		return -ENODEV;
	return ipa_fmwk_usb.ipa_usb_xdci_connect(ul_chan_params, dl_chan_params, ul_out_params, dl_out_params, connect_params);
}
EXPORT_SYMBOL(ipa_usb_xdci_connect);

int ipa_usb_xdci_disconnect(u32 ul_clnt_hdl, u32 dl_clnt_hdl, enum ipa_usb_teth_prot teth_prot)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_xdci_disconnect)
		return -ENODEV;
	return ipa_fmwk_usb.ipa_usb_xdci_disconnect(ul_clnt_hdl, dl_clnt_hdl, teth_prot);
}
EXPORT_SYMBOL(ipa_usb_xdci_disconnect);

int ipa_usb_deinit_teth_prot(enum ipa_usb_teth_prot teth_prot)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_deinit_teth_prot)
		return -ENODEV;
	return ipa_fmwk_usb.ipa_usb_deinit_teth_prot(teth_prot);
}
EXPORT_SYMBOL(ipa_usb_deinit_teth_prot);

int ipa_usb_xdci_suspend(u32 ul_clnt_hdl, u32 dl_clnt_hdl, enum ipa_usb_teth_prot teth_prot, bool with_remote_wakeup)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_xdci_suspend)
		return -ENODEV;
	return ipa_fmwk_usb.ipa_usb_xdci_suspend(ul_clnt_hdl, dl_clnt_hdl, teth_prot, with_remote_wakeup);
}
EXPORT_SYMBOL(ipa_usb_xdci_suspend);

int ipa_usb_xdci_resume(u32 ul_clnt_hdl, u32 dl_clnt_hdl, enum ipa_usb_teth_prot teth_prot)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_xdci_resume)
		return -ENODEV;
	return ipa_fmwk_usb.ipa_usb_xdci_resume(ul_clnt_hdl, dl_clnt_hdl, teth_prot);
}
EXPORT_SYMBOL(ipa_usb_xdci_resume);

bool ipa_usb_is_teth_prot_connected(enum ipa_usb_teth_prot usb_teth_prot)
{
	if (!ipa_fmwk_usb_ready || !ipa_fmwk_usb.ipa_usb_is_teth_prot_connected)
		return false;
	return ipa_fmwk_usb.ipa_usb_is_teth_prot_connected(usb_teth_prot);
}
EXPORT_SYMBOL(ipa_usb_is_teth_prot_connected);

int ipa_wdi_init(struct ipa_wdi_init_in_params *in, struct ipa_wdi_init_out_params *out)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_init)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_init(in, out);
}
EXPORT_SYMBOL(ipa_wdi_init);

int ipa_wdi_cleanup(void)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_cleanup)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_cleanup();
}
EXPORT_SYMBOL(ipa_wdi_cleanup);

int ipa_wdi_reg_intf(struct ipa_wdi_reg_intf_in_params *in)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_reg_intf)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_reg_intf(in);
}
EXPORT_SYMBOL(ipa_wdi_reg_intf);

int ipa_wdi_dereg_intf(const char *netdev_name)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_dereg_intf)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_dereg_intf(netdev_name);
}
EXPORT_SYMBOL(ipa_wdi_dereg_intf);

int ipa_wdi_conn_pipes(struct ipa_wdi_conn_in_params *in, struct ipa_wdi_conn_out_params *out)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_conn_pipes)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_conn_pipes(in, out);
}
EXPORT_SYMBOL(ipa_wdi_conn_pipes);

int ipa_wdi_disconn_pipes(void)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_disconn_pipes)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_disconn_pipes();
}
EXPORT_SYMBOL(ipa_wdi_disconn_pipes);

int ipa_wdi_enable_pipes(void)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_enable_pipes)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_enable_pipes();
}
EXPORT_SYMBOL(ipa_wdi_enable_pipes);

int ipa_wdi_disable_pipes(void)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_disable_pipes)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_disable_pipes();
}
EXPORT_SYMBOL(ipa_wdi_disable_pipes);

int ipa_wdi_set_perf_profile(struct ipa_wdi_perf_profile *profile)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_set_perf_profile)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_set_perf_profile(profile);
}
EXPORT_SYMBOL(ipa_wdi_set_perf_profile);

int ipa_wdi_create_smmu_mapping(u32 num_buffers, struct ipa_wdi_buffer_info *info)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_create_smmu_mapping)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_create_smmu_mapping(num_buffers, info);
}
EXPORT_SYMBOL(ipa_wdi_create_smmu_mapping);

int ipa_wdi_release_smmu_mapping(u32 num_buffers, struct ipa_wdi_buffer_info *info)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_release_smmu_mapping)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_release_smmu_mapping(num_buffers, info);
}
EXPORT_SYMBOL(ipa_wdi_release_smmu_mapping);

int ipa_wdi_get_stats(struct IpaHwStatsWDIInfoData_t *stats)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_get_stats)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_get_stats(stats);
}
EXPORT_SYMBOL(ipa_wdi_get_stats);

int ipa_wdi_bw_monitor(struct ipa_wdi_bw_info *info)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_bw_monitor)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_bw_monitor(info);
}
EXPORT_SYMBOL(ipa_wdi_bw_monitor);

int ipa_wdi_sw_stats(struct ipa_wdi_tx_info *info)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_sw_stats)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_sw_stats(info);
}
EXPORT_SYMBOL(ipa_wdi_sw_stats);

int ipa_get_wdi_version(void)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_get_wdi_version)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_get_wdi_version();
}
EXPORT_SYMBOL(ipa_get_wdi_version);

bool ipa_wdi_is_tx1_used(void)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_is_tx1_used)
		return false;
	return ipa_fmwk_wdi3.ipa_wdi_is_tx1_used();
}
EXPORT_SYMBOL(ipa_wdi_is_tx1_used);

int ipa_wdi_get_capabilities(struct ipa_wdi_capabilities_out_params *out)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_get_capabilities)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_get_capabilities(out);
}
EXPORT_SYMBOL(ipa_wdi_get_capabilities);

int ipa_wdi_init_per_inst(struct ipa_wdi_init_in_params *in, struct ipa_wdi_init_out_params *out)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_init_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_init_per_inst(in, out);
}
EXPORT_SYMBOL(ipa_wdi_init_per_inst);

int ipa_wdi_cleanup_per_inst(u32 hdl)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_cleanup_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_cleanup_per_inst(hdl);
}
EXPORT_SYMBOL(ipa_wdi_cleanup_per_inst);

int ipa_wdi_reg_intf_per_inst(struct ipa_wdi_reg_intf_in_params *in)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_reg_intf_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_reg_intf_per_inst(in);
}
EXPORT_SYMBOL(ipa_wdi_reg_intf_per_inst);

int ipa_wdi_dereg_intf_per_inst(const char *netdev_name, u32 hdl)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_dereg_intf_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_dereg_intf_per_inst(netdev_name, hdl);
}
EXPORT_SYMBOL(ipa_wdi_dereg_intf_per_inst);

int ipa_wdi_conn_pipes_per_inst(struct ipa_wdi_conn_in_params *in, struct ipa_wdi_conn_out_params *out)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_conn_pipes_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_conn_pipes_per_inst(in, out);
}
EXPORT_SYMBOL(ipa_wdi_conn_pipes_per_inst);

int ipa_wdi_disconn_pipes_per_inst(u32 hdl)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_disconn_pipes_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_disconn_pipes_per_inst(hdl);
}
EXPORT_SYMBOL(ipa_wdi_disconn_pipes_per_inst);

int ipa_wdi_enable_pipes_per_inst(u32 hdl)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_enable_pipes_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_enable_pipes_per_inst(hdl);
}
EXPORT_SYMBOL(ipa_wdi_enable_pipes_per_inst);

int ipa_wdi_disable_pipes_per_inst(u32 hdl)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_disable_pipes_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_disable_pipes_per_inst(hdl);
}
EXPORT_SYMBOL(ipa_wdi_disable_pipes_per_inst);

int ipa_wdi_set_perf_profile_per_inst(u32 hdl, struct ipa_wdi_perf_profile *profile)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_set_perf_profile_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_set_perf_profile_per_inst(hdl, profile);
}
EXPORT_SYMBOL(ipa_wdi_set_perf_profile_per_inst);

int ipa_wdi_create_smmu_mapping_per_inst(u32 hdl, u32 num_buffers, struct ipa_wdi_buffer_info *info)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_create_smmu_mapping_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_create_smmu_mapping_per_inst(hdl, num_buffers, info);
}
EXPORT_SYMBOL(ipa_wdi_create_smmu_mapping_per_inst);

int ipa_wdi_release_smmu_mapping_per_inst(u32 hdl, u32 num_buffers, struct ipa_wdi_buffer_info *info)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_release_smmu_mapping_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_release_smmu_mapping_per_inst(hdl, num_buffers, info);
}
EXPORT_SYMBOL(ipa_wdi_release_smmu_mapping_per_inst);

int ipa_wdi_opt_dpath_register_flt_cb_per_inst(ipa_wdi_hdl_t hdl, ipa_wdi_opt_dpath_flt_rsrv_cb flt_rsrv_cb, ipa_wdi_opt_dpath_flt_rsrv_rel_cb flt_rsrv_rel_cb, ipa_wdi_opt_dpath_flt_add_cb flt_add_cb, ipa_wdi_opt_dpath_flt_rem_cb flt_rem_cb)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_register_flt_cb_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_register_flt_cb_per_inst(hdl, flt_rsrv_cb, flt_rsrv_rel_cb, flt_add_cb, flt_rem_cb);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_register_flt_cb_per_inst);

int ipa_wdi_opt_dpath_notify_flt_rsvd_per_inst(ipa_wdi_hdl_t hdl, bool is_success)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_notify_flt_rsvd_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_notify_flt_rsvd_per_inst(hdl, is_success);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_notify_flt_rsvd_per_inst);

int ipa_wdi_opt_dpath_notify_flt_rlsd_per_inst(ipa_wdi_hdl_t hdl, bool is_success)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_notify_flt_rlsd_per_inst)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_notify_flt_rlsd_per_inst(hdl, is_success);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_notify_flt_rlsd_per_inst);

int ipa_wdi_opt_dpath_rsrv_filter_req(struct ipa_wlan_opt_dp_rsrv_filter_req_msg_v01 *req, struct ipa_wlan_opt_dp_rsrv_filter_resp_msg_v01 *resp)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_rsrv_filter_req)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_rsrv_filter_req(req, resp);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_rsrv_filter_req);

int ipa_wdi_opt_dpath_add_filter_req(struct ipa_wlan_opt_dp_add_filter_req_msg_v01 *req, struct ipa_wlan_opt_dp_add_filter_complt_ind_msg_v01 *ind)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_add_filter_req)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_add_filter_req(req, ind);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_add_filter_req);

int ipa_wdi_opt_dpath_remove_filter_req(struct ipa_wlan_opt_dp_remove_filter_req_msg_v01 *req, struct ipa_wlan_opt_dp_remove_filter_complt_ind_msg_v01 *ind)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_remove_filter_req)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_remove_filter_req(req, ind);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_remove_filter_req);

int ipa_wdi_opt_dpath_remove_all_filter_req(struct ipa_wlan_opt_dp_remove_all_filter_req_msg_v01 *req, struct ipa_wlan_opt_dp_remove_all_filter_resp_msg_v01 *resp)
{
	if (!ipa_fmwk_wdi3_ready || !ipa_fmwk_wdi3.ipa_wdi_opt_dpath_remove_all_filter_req)
		return -ENODEV;
	return ipa_fmwk_wdi3.ipa_wdi_opt_dpath_remove_all_filter_req(req, resp);
}
EXPORT_SYMBOL(ipa_wdi_opt_dpath_remove_all_filter_req);

int ipa_qdss_conn_pipes(struct ipa_qdss_conn_in_params *in, struct ipa_qdss_conn_out_params *out)
{
	if (!ipa_fmwk_qdss_ready || !ipa_fmwk_qdss.ipa_qdss_conn_pipes)
		return -ENODEV;
	return ipa_fmwk_qdss.ipa_qdss_conn_pipes(in, out);
}
EXPORT_SYMBOL(ipa_qdss_conn_pipes);

int ipa_qdss_disconn_pipes(void)
{
	if (!ipa_fmwk_qdss_ready || !ipa_fmwk_qdss.ipa_qdss_disconn_pipes)
		return -ENODEV;
	return ipa_fmwk_qdss.ipa_qdss_disconn_pipes();
}
EXPORT_SYMBOL(ipa_qdss_disconn_pipes);

int ipa_bridge_init(struct ipa_bridge_init_params *params, u32 *hdl)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_init)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_init(params, hdl);
}
EXPORT_SYMBOL(ipa_bridge_init);

int ipa_bridge_connect(u32 hdl)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_connect)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_connect(hdl);
}
EXPORT_SYMBOL(ipa_bridge_connect);

int ipa_bridge_set_perf_profile(u32 hdl, u32 bandwidth)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_set_perf_profile)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_set_perf_profile(hdl, bandwidth);
}
EXPORT_SYMBOL(ipa_bridge_set_perf_profile);

int ipa_bridge_disconnect(u32 hdl)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_disconnect)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_disconnect(hdl);
}
EXPORT_SYMBOL(ipa_bridge_disconnect);

int ipa_bridge_suspend(u32 hdl)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_suspend)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_suspend(hdl);
}
EXPORT_SYMBOL(ipa_bridge_suspend);

int ipa_bridge_resume(u32 hdl)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_resume)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_resume(hdl);
}
EXPORT_SYMBOL(ipa_bridge_resume);

int ipa_bridge_tx_dp(u32 hdl, struct sk_buff *skb, struct ipa_tx_meta *metadata)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_tx_dp)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_tx_dp(hdl, skb, metadata);
}
EXPORT_SYMBOL(ipa_bridge_tx_dp);

int ipa_bridge_cleanup(u32 hdl)
{
	if (!ipa_fmwk_gsb_ready || !ipa_fmwk_gsb.ipa_bridge_cleanup)
		return -ENODEV;
	return ipa_fmwk_gsb.ipa_bridge_cleanup(hdl);
}
EXPORT_SYMBOL(ipa_bridge_cleanup);

int ipa_uc_offload_reg_intf(struct ipa_uc_offload_intf_params *in, struct ipa_uc_offload_out_params *out)
{
	if (!ipa_fmwk_uc_offload_ready || !ipa_fmwk_uc_offload.ipa_uc_offload_reg_intf)
		return -ENODEV;
	return ipa_fmwk_uc_offload.ipa_uc_offload_reg_intf(in, out);
}
EXPORT_SYMBOL(ipa_uc_offload_reg_intf);

int ipa_uc_offload_cleanup(u32 clnt_hdl)
{
	if (!ipa_fmwk_uc_offload_ready || !ipa_fmwk_uc_offload.ipa_uc_offload_cleanup)
		return -ENODEV;
	return ipa_fmwk_uc_offload.ipa_uc_offload_cleanup(clnt_hdl);
}
EXPORT_SYMBOL(ipa_uc_offload_cleanup);

int ipa_uc_offload_conn_pipes(struct ipa_uc_offload_conn_in_params *in, struct ipa_uc_offload_conn_out_params *out)
{
	if (!ipa_fmwk_uc_offload_ready || !ipa_fmwk_uc_offload.ipa_uc_offload_conn_pipes)
		return -ENODEV;
	return ipa_fmwk_uc_offload.ipa_uc_offload_conn_pipes(in, out);
}
EXPORT_SYMBOL(ipa_uc_offload_conn_pipes);

int ipa_uc_offload_disconn_pipes(u32 clnt_hdl)
{
	if (!ipa_fmwk_uc_offload_ready || !ipa_fmwk_uc_offload.ipa_uc_offload_disconn_pipes)
		return -ENODEV;
	return ipa_fmwk_uc_offload.ipa_uc_offload_disconn_pipes(clnt_hdl);
}
EXPORT_SYMBOL(ipa_uc_offload_disconn_pipes);

int ipa_set_perf_profile(struct ipa_perf_profile *profile)
{
	if (!ipa_fmwk_uc_offload_ready || !ipa_fmwk_uc_offload.ipa_set_perf_profile)
		return -ENODEV;
	return ipa_fmwk_uc_offload.ipa_set_perf_profile(profile);
}
EXPORT_SYMBOL(ipa_set_perf_profile);

int ipa_uc_offload_reg_rdyCB(struct ipa_uc_ready_params *param)
{
	if (!ipa_fmwk_uc_offload_ready || !ipa_fmwk_uc_offload.ipa_uc_offload_reg_rdyCB)
		return -ENODEV;
	return ipa_fmwk_uc_offload.ipa_uc_offload_reg_rdyCB(param);
}
EXPORT_SYMBOL(ipa_uc_offload_reg_rdyCB);

void ipa_uc_offload_dereg_rdyCB(enum ipa_uc_offload_proto proto)
{
	if (ipa_fmwk_uc_offload_ready && ipa_fmwk_uc_offload.ipa_uc_offload_dereg_rdyCB)
		ipa_fmwk_uc_offload.ipa_uc_offload_dereg_rdyCB(proto);
}
EXPORT_SYMBOL(ipa_uc_offload_dereg_rdyCB);

int ipa_mhi_init(struct ipa_mhi_init_params *params)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_init)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_init(params);
}
EXPORT_SYMBOL(ipa_mhi_init);

int ipa_mhi_start(struct ipa_mhi_start_params *params)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_start)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_start(params);
}
EXPORT_SYMBOL(ipa_mhi_start);

int ipa_mhi_connect_pipe(struct ipa_mhi_connect_params *in, u32 *clnt_hdl)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_connect_pipe)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_connect_pipe(in, clnt_hdl);
}
EXPORT_SYMBOL(ipa_mhi_connect_pipe);

int ipa_mhi_disconnect_pipe(u32 clnt_hdl)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_disconnect_pipe)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_disconnect_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_mhi_disconnect_pipe);

int ipa_mhi_suspend(bool force)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_suspend)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_suspend(force);
}
EXPORT_SYMBOL(ipa_mhi_suspend);

int ipa_mhi_resume(void)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_resume)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_resume();
}
EXPORT_SYMBOL(ipa_mhi_resume);

void ipa_mhi_destroy(void)
{
	if (ipa_fmwk_mhi_ready && ipa_fmwk_mhi.ipa_mhi_destroy)
		ipa_fmwk_mhi.ipa_mhi_destroy();
}
EXPORT_SYMBOL(ipa_mhi_destroy);

int ipa_mhi_handle_ipa_config_req(struct ipa_config_req_msg_v01 *config_req)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_handle_ipa_config_req)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_handle_ipa_config_req(config_req);
}
EXPORT_SYMBOL(ipa_mhi_handle_ipa_config_req);

int ipa_mhi_update_mstate(enum ipa_mhi_mstate mstate_info)
{
	if (!ipa_fmwk_mhi_ready || !ipa_fmwk_mhi.ipa_mhi_update_mstate)
		return -ENODEV;
	return ipa_fmwk_mhi.ipa_mhi_update_mstate(mstate_info);
}
EXPORT_SYMBOL(ipa_mhi_update_mstate);

int ipa_wigig_init(struct ipa_wigig_init_in_params *in, struct ipa_wigig_init_out_params *out)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_init)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_init(in, out);
}
EXPORT_SYMBOL(ipa_wigig_init);

int ipa_wigig_cleanup(void)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_cleanup)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_cleanup();
}
EXPORT_SYMBOL(ipa_wigig_cleanup);

bool ipa_wigig_is_smmu_enabled(void)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_is_smmu_enabled)
		return false;
	return ipa_fmwk_wigig.ipa_wigig_is_smmu_enabled();
}
EXPORT_SYMBOL(ipa_wigig_is_smmu_enabled);

int ipa_wigig_reg_intf(struct ipa_wigig_reg_intf_in_params *in)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_reg_intf)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_reg_intf(in);
}
EXPORT_SYMBOL(ipa_wigig_reg_intf);

int ipa_wigig_dereg_intf(const char *netdev_name)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_dereg_intf)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_dereg_intf(netdev_name);
}
EXPORT_SYMBOL(ipa_wigig_dereg_intf);

int ipa_wigig_conn_rx_pipe(struct ipa_wigig_conn_rx_in_params *in, struct ipa_wigig_conn_out_params *out)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_conn_rx_pipe)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_conn_rx_pipe(in, out);
}
EXPORT_SYMBOL(ipa_wigig_conn_rx_pipe);

int ipa_wigig_conn_rx_pipe_smmu(struct ipa_wigig_conn_rx_in_params_smmu *in, struct ipa_wigig_conn_out_params *out)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_conn_rx_pipe_smmu)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_conn_rx_pipe_smmu(in, out);
}
EXPORT_SYMBOL(ipa_wigig_conn_rx_pipe_smmu);

int ipa_wigig_conn_client(struct ipa_wigig_conn_tx_in_params *in, struct ipa_wigig_conn_out_params *out)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_conn_client)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_conn_client(in, out);
}
EXPORT_SYMBOL(ipa_wigig_conn_client);

int ipa_wigig_conn_client_smmu(struct ipa_wigig_conn_tx_in_params_smmu *in, struct ipa_wigig_conn_out_params *out)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_conn_client_smmu)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_conn_client_smmu(in, out);
}
EXPORT_SYMBOL(ipa_wigig_conn_client_smmu);

int ipa_wigig_disconn_pipe(enum ipa_client_type client)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_disconn_pipe)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_disconn_pipe(client);
}
EXPORT_SYMBOL(ipa_wigig_disconn_pipe);

int ipa_wigig_enable_pipe(enum ipa_client_type client)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_enable_pipe)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_enable_pipe(client);
}
EXPORT_SYMBOL(ipa_wigig_enable_pipe);

int ipa_wigig_disable_pipe(enum ipa_client_type client)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_disable_pipe)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_disable_pipe(client);
}
EXPORT_SYMBOL(ipa_wigig_disable_pipe);

int ipa_wigig_tx_dp(enum ipa_client_type dst, struct sk_buff *skb)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_tx_dp)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_tx_dp(dst, skb);
}
EXPORT_SYMBOL(ipa_wigig_tx_dp);

int ipa_wigig_set_perf_profile(u32 max_supported_bw_mbps)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_set_perf_profile)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_set_perf_profile(max_supported_bw_mbps);
}
EXPORT_SYMBOL(ipa_wigig_set_perf_profile);

int ipa_wigig_save_regs(void)
{
	if (!ipa_fmwk_wigig_ready || !ipa_fmwk_wigig.ipa_wigig_save_regs)
		return -ENODEV;
	return ipa_fmwk_wigig.ipa_wigig_save_regs();
}
EXPORT_SYMBOL(ipa_wigig_save_regs);

int ipa_eth_register_ready_cb(struct ipa_eth_ready *ready_info)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_register_ready_cb)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_register_ready_cb(ready_info);
}
EXPORT_SYMBOL(ipa_eth_register_ready_cb);

int ipa_eth_unregister_ready_cb(struct ipa_eth_ready *ready_info)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_unregister_ready_cb)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_unregister_ready_cb(ready_info);
}
EXPORT_SYMBOL(ipa_eth_unregister_ready_cb);

int ipa_eth_client_conn_pipes(struct ipa_eth_client *client)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_client_conn_pipes)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_client_conn_pipes(client);
}
EXPORT_SYMBOL(ipa_eth_client_conn_pipes);

int ipa_eth_client_disconn_pipes(struct ipa_eth_client *client)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_client_disconn_pipes)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_client_disconn_pipes(client);
}
EXPORT_SYMBOL(ipa_eth_client_disconn_pipes);

int ipa_eth_client_reg_intf(struct ipa_eth_intf_info *intf)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_client_reg_intf)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_client_reg_intf(intf);
}
EXPORT_SYMBOL(ipa_eth_client_reg_intf);

int ipa_eth_client_unreg_intf(struct ipa_eth_intf_info *intf)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_client_unreg_intf)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_client_unreg_intf(intf);
}
EXPORT_SYMBOL(ipa_eth_client_unreg_intf);

int ipa_eth_client_set_perf_profile(struct ipa_eth_client *client, struct ipa_eth_perf_profile *profile)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_client_set_perf_profile)
		return -ENODEV;
	return ipa_fmwk_eth.ipa_eth_client_set_perf_profile(client, profile);
}
EXPORT_SYMBOL(ipa_eth_client_set_perf_profile);

enum ipa_client_type ipa_eth_get_ipa_client_type_from_eth_type(enum ipa_eth_client_type eth_client_type, enum ipa_eth_pipe_direction dir)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_get_ipa_client_type_from_eth_type)
		return (enum ipa_client_type)0;
	return ipa_fmwk_eth.ipa_eth_get_ipa_client_type_from_eth_type(eth_client_type, dir);
}
EXPORT_SYMBOL(ipa_eth_get_ipa_client_type_from_eth_type);

bool ipa_eth_client_exist(enum ipa_eth_client_type eth_client_type, int inst_id)
{
	if (!ipa_fmwk_eth_ready || !ipa_fmwk_eth.ipa_eth_client_exist)
		return false;
	return ipa_fmwk_eth.ipa_eth_client_exist(eth_client_type, inst_id);
}
EXPORT_SYMBOL(ipa_eth_client_exist);

/*
 * Downstream SCM helpers used by ipam, implemented over the
 * SMCCC SIP interface with the downstream service/command IDs
 * (drivers/firmware/qcom_scm.h in the sm8550 tree:
 * SVC_UTIL=0x03, UTIL_GET_SEC_DUMP_STATE=0x10, SVC_MP=0x0c,
 * MP_MEM_PROTECT_REGION_ID=0x10). Argument encoding follows
 * scm_smc_call: x1 = QCOM_SCM_ARGS(n), args from x2.
 */
#define IPA_SCM_FNID(s, c)	((((s) & 0xFF) << 8) | ((c) & 0xFF))
/* QCOM_SCM_INTERRUPTED: TZ was preempted, call must be retried. */
#define IPA_SCM_INTERRUPTED	1
/* Bounded so a stuck TZ cannot hang the caller forever. */
#define IPA_SCM_MAX_ATTEMPTS	100

int qcom_scm_get_sec_dump_state(u32 *dump_state)
{
	struct arm_smccc_res res;
	int attempts = 0;

	do {
		arm_smccc_smc(ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL,
					 ARM_SMCCC_SMC_64,
					 ARM_SMCCC_OWNER_SIP,
					 IPA_SCM_FNID(0x03, 0x10)),
			      0, 0, 0, 0, 0, 0, 0, &res);
	} while (res.a0 == IPA_SCM_INTERRUPTED &&
		 ++attempts < IPA_SCM_MAX_ATTEMPTS);
	if (!res.a0 && dump_state)
		*dump_state = res.a1;
	return res.a0;
}
EXPORT_SYMBOL(qcom_scm_get_sec_dump_state);

int qcom_scm_mem_protect_region_id(phys_addr_t paddr, size_t size)
{
	struct arm_smccc_res res;
	int attempts = 0;

	do {
		arm_smccc_smc(ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL,
					 ARM_SMCCC_SMC_64,
					 ARM_SMCCC_OWNER_SIP,
					 IPA_SCM_FNID(0x0c, 0x10)),
			      2 /* QCOM_SCM_ARGS(2): 2 VAL args */, paddr, size,
			      0, 0, 0, 0, &res);
	} while (res.a0 == IPA_SCM_INTERRUPTED &&
		 ++attempts < IPA_SCM_MAX_ATTEMPTS);
	return res.a0;
}
EXPORT_SYMBOL(qcom_scm_mem_protect_region_id);
