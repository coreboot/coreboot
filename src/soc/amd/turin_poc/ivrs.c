/* SPDX-License-Identifier: GPL-2.0-only */

#include <amdblocks/acpi.h>
#include <console/console.h>
#include <device/device.h>
#include <device/pci.h>
#include <soc/fabric.h>

static const struct turin_root_bridge *ivhd_root(const struct device *domain, bool report)
{
	if (!domain || !domain->enabled || domain->path.type != DEVICE_PATH_DOMAIN)
		return NULL;
	const unsigned int id = dev_get_domain_id(domain);
	const struct turin_root_bridge *root = turin_get_root_bridge(id);
	const struct bus *bus = domain->downstream;
	const char *error = NULL;

	if (!bus)
		error = "no downstream bus";
	else if (!root)
		error = "no discovered root";
	else if (root->physical_rb >= TURIN_ROOT_BRIDGES_PER_SOCKET)
		error = "physical root index out of range";
	else if (root->segment_group != bus->segment_group)
		error = "segment mismatch";
	else if (root->bus_base != bus->secondary)
		error = "secondary bus mismatch";
	else if (bus->subordinate < root->bus_base || bus->subordinate > root->bus_limit)
		error = "subordinate bus outside decoded range";
	else if (bus->max_subordinate < bus->subordinate ||
		 bus->max_subordinate > root->bus_limit)
		error = "maximum subordinate bus outside decoded range";
	else
		return root;

	if (report)
		printk(BIOS_ERR, "Turin IVRS: domain %u: %s\n", id, error);
	return NULL;
}

static bool has_iommu(const struct device *domain)
{
	const struct device *iommu = pcidev_path_behind(domain->downstream, PCI_DEVFN(0, 2));

	return iommu && iommu->enabled;
}

static struct device *ivhd_peer(const struct device *domain,
			       const struct turin_root_bridge *owner, bool report)
{
	/* NbioGetBusDecodeRange pairs NBIO n and n+4 on the same socket. */
	if (owner->nbio_id >= 4) {
		if (report)
			printk(BIOS_WARNING, "Turin IVRS: NBIO%u domain %u owns an IOMMU; "
			       "expected NBIO0-3\n", owner->nbio_id, dev_get_domain_id(domain));
		return NULL;
	}

	struct device *candidate = NULL, *peer = NULL;
	while ((candidate = dev_find_path(candidate, DEVICE_PATH_DOMAIN))) {
		const struct turin_root_bridge *root = ivhd_root(candidate, false);
		if (!root || root->socket != owner->socket || root->die != owner->die ||
		    root->segment_group != owner->segment_group ||
		    root->nbio_id != owner->nbio_id + 4)
			continue;
		/* Fabric discovery rejects overlapping decoded windows in a segment.
		 * ivhd_root() also bounds each domain's buses within its decoded window.
		 */
		if (has_iommu(candidate)) {
			if (report)
				printk(BIOS_ERR, "Turin IVRS: NBIO%u peer (domain %u) of "
				       "domain %u has its own IOMMU\n", root->nbio_id,
				       dev_get_domain_id(candidate), dev_get_domain_id(domain));
			return NULL;
		}
		if (peer) {
			if (report)
				printk(BIOS_ERR, "Turin IVRS: domains %u and %u both match "
				       "NBIO%u peer of domain %u\n", dev_get_domain_id(peer),
				       dev_get_domain_id(candidate), root->nbio_id,
				       dev_get_domain_id(domain));
			return NULL;
		}
		peer = candidate;
	}
	return peer;
}

struct device *soc_acpi_ivhd_domain(struct device *iommu_domain, unsigned int index)
{
	const struct turin_root_bridge *owner = ivhd_root(iommu_domain, false);

	if (!owner)
		return NULL;
	if (index != 1)
		return index == 0 ? iommu_domain : NULL;
	return ivhd_peer(iommu_domain, owner, false);
}

bool soc_acpi_madt_domain_valid(const struct device *domain)
{
	/* MADT visits each domain once; the three IVHD writers stay silent. */
	const struct turin_root_bridge *root = ivhd_root(domain, true);

	if (!root)
		return false;
	if (has_iommu(domain)) {
		ivhd_peer(domain, root, true);
		return true;
	}

	struct device *owner = NULL;
	while ((owner = dev_find_path(owner, DEVICE_PATH_DOMAIN))) {
		const struct turin_root_bridge *owner_root = ivhd_root(owner, false);

		if (owner_root && has_iommu(owner) &&
		    ivhd_peer(owner, owner_root, false) == domain)
			return true;
	}
	printk(BIOS_ERR, "Turin IVRS: NBIO%u domain %u has no IOMMU owner; "
	       "omitting its MADT IOAPIC\n", root->nbio_id, dev_get_domain_id(domain));
	return false;
}
