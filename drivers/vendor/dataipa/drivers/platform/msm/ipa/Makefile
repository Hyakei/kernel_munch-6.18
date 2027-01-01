# SPDX-License-Identifier: GPL-2.0-only
# Minimum viable core only. Deferred: ipa_mhi_proxy.o, ipa_clients/,
# ipa_test_module/, test/, ipa_tsp.o, ipahal_tsp.o,
# ipa_dt_replacement.o, regdump ipa5.0/ipa5.5.
# ipa_reg_dump.o deferred: pin 4.5 hwio headers lack the
# profiling/debug structs ipa_reg_dump.h references.
# rmnet_ctl_ipa.o/rmnet_ll_ipa.o verified to call no datarmnet
# symbols, so they stay in core (not behind DATARMNET).
obj-y += ipam.o ipa_fmwk_munch.o
ipam-objs += ipa_rm.o \
	ipa_rm_dependency_graph.o \
	ipa_rm_peers_list.o \
	ipa_rm_resource.o \
	ipa_rm_inactivity_timer.o \
	ipa_v3/ipa.o \
	ipa_v3/ipa_debugfs.o \
	ipa_v3/ipa_hdr.o \
	ipa_v3/ipa_flt.o \
	ipa_v3/ipa_rt.o \
	ipa_v3/ipa_dp.o \
	ipa_v3/ipa_client.o \
	ipa_v3/ipa_utils.o \
	ipa_v3/ipa_nat.o \
	ipa_v3/ipa_intf.o \
	ipa_v3/teth_bridge.o \
	ipa_v3/ipa_interrupts.o \
	ipa_v3/ipa_uc.o \
	ipa_v3/ipa_uc_wdi.o \
	ipa_v3/ipa_dma.o \
	ipa_v3/ipa_uc_mhi.o \
	ipa_v3/ipa_mhi.o \
	ipa_v3/ipa_uc_ntn.o \
	ipa_v3/ipa_hw_stats.o \
	ipa_v3/ipa_pm.o \
	ipa_v3/ipa_wdi3_i.o \
	ipa_v3/ipa_odl.o \
	ipa_v3/ipa_wigig_i.o \
	ipa_v3/ipa_qdss.o \
	ipa_v3/ipa_uc_holb_monitor.o \
	ipa_v3/ipahal/ipahal.o \
	ipa_v3/ipahal/ipahal_reg.o \
	ipa_v3/ipahal/ipahal_fltrt.o \
	ipa_v3/ipahal/ipahal_hw_stats.o \
	ipa_v3/ipahal/ipahal_nat.o \
	ipa_v3/ipa_eth_i.o \
	ipa_v3/ipa_stats.o \
	ipa_v3/ipa_net.o \
	ipa_v3/rmnet_ipa.o \
	ipa_v3/ipa_qmi_service_v01.o \
	ipa_v3/ipa_qmi_service.o \
	ipa_v3/rmnet_ctl_ipa.o \
	ipa_v3/rmnet_ipa_fd_ioctl.o \
	ipa_v3/rmnet_ll_ipa.o
ifeq ($(CONFIG_MUNCH_VENDOR_IPA3_MPM),y)
ipam-objs += ipa_v3/ipa_mpm.o
endif
