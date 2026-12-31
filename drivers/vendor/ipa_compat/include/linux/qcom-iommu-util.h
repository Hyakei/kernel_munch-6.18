/* SPDX-License-Identifier: GPL-2.0-only */
/* munch IPA3 stage 2B: only the symbols ipa.c actually uses.
 * Returns 0 = standard (non-fastmap, non-bypass) mapping config;
 * do not assume 6.18 SMMU fastmap. DOMAIN_ATTR_S1_BYPASS/FAST only
 * appear in the pin's <5.13 branch, dead on 6.18. */
#ifndef _MUNCH_IPA_COMPAT_QCOM_IOMMU_UTIL_H
#define _MUNCH_IPA_COMPAT_QCOM_IOMMU_UTIL_H
#include <linux/iommu.h>
#define QCOM_IOMMU_MAPPING_CONF_S1_BYPASS BIT(0)
#define QCOM_IOMMU_MAPPING_CONF_FAST BIT(1)
static inline int qcom_iommu_get_mappings_configuration(struct iommu_domain *domain)
{
	(void)domain;
	return 0;
}
#endif
