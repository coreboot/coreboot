/* SPDX-License-Identifier: BSD-3-Clause */

#include <cbfs.h>
#include <cbfs_glue.h>
#include <commonlib/bsd/cbfs_private.h>
#include <commonlib/bsd/fmap_serialized.h>
#include <ecbfs.h>
#include <fmap.h>
#include <libpayload.h>
#include <stdio.h>
#include <string.h>
#include <sysinfo.h>

#define ECBFS_PREFIX "ECBFS_"

struct ecbfs_boot_device {
	char parent_area[FMAP_STRLEN];
	bool is_rw;
	struct cbfs_boot_device cbd;
};

static struct ecbfs_boot_device *ecbfs_get_boot_device(const char *area)
{
	static struct ecbfs_boot_device ecbfs;
	const char *parent_area = area;
	size_t mcache_size = 0;
	void *mcache;

	if (ecbfs.cbd.mcache) {
		if (!area && ecbfs.is_rw)
			return &ecbfs;
		if (area && !ecbfs.is_rw && strncmp(ecbfs.parent_area, area, FMAP_STRLEN) == 0)
			return &ecbfs;

		cbfs_unmap(ecbfs.cbd.mcache);
		memset(&ecbfs, 0, sizeof(ecbfs));
	}

	if (!area)
		mcache = cbfs_map(ECBFS_MCACHE_FILENAME, &mcache_size);
	else if (!strcmp(area, "COREBOOT"))
		mcache = cbfs_ro_map(ECBFS_MCACHE_FILENAME, &mcache_size);
	else
		mcache = cbfs_unverified_area_map(area, ECBFS_MCACHE_FILENAME, &mcache_size);

	if (!mcache) {
		LOG("Extended CBFS mcache '%s' not found in '%s'\n",
		    ECBFS_MCACHE_FILENAME, area ? area : "<current RW CBFS>");
		return NULL;
	}

	if (!parent_area &&
	    fmap_locate_area_by_offset(lib_sysinfo.cbfs_offset, lib_sysinfo.cbfs_size,
				       &parent_area) != CB_SUCCESS) {
		ERROR("Failed to locate FMAP area for offset %#llx size %#llx\n",
		      (unsigned long long)lib_sysinfo.cbfs_offset,
		      (unsigned long long)lib_sysinfo.cbfs_size);
		cbfs_unmap(mcache);
		return NULL;
	}

	snprintf(ecbfs.parent_area, sizeof(ecbfs.parent_area), "%.*s", FMAP_STRLEN,
		 parent_area);
	ecbfs.is_rw = (area == NULL);
	ecbfs.cbd.mcache = mcache;
	ecbfs.cbd.mcache_size = mcache_size;

	return &ecbfs;
}

enum cb_err ecbfs_lookup(const char *area, const char *name, union cbfs_mdata *mdata,
			 size_t *data_offset, cbfs_dev_t *dev_out)
{
	char ecbfs_name[sizeof(ECBFS_PREFIX) + FMAP_STRLEN];
	struct ecbfs_boot_device *ecbfs;
	size_t base_offset = 0;
	size_t size = 0;
	enum cb_err ret;

	if (strcmp(name, ECBFS_MCACHE_FILENAME) == 0)
		return CB_CBFS_NOT_FOUND;

	ecbfs = ecbfs_get_boot_device(area);
	if (!ecbfs || !ecbfs->cbd.mcache_size)
		return CB_CBFS_NOT_FOUND;

	ret = cbfs_mcache_lookup(ecbfs->cbd.mcache, ecbfs->cbd.mcache_size, name, mdata,
				 data_offset);
	if (ret != CB_SUCCESS)
		return ret;

	/*
	 * Defer secondary storage initialization until cbfs_mcache_lookup()
	 * confirms the file resides in ECBFS. This avoids spinning up block
	 * storage on missing-file probes or RO-fallback lookups, and ensures
	 * storage init errors only fail lookups for files actually in ECBFS.
	 */
	if (!ecbfs->cbd.dev.size) {
		snprintf(ecbfs_name, sizeof(ecbfs_name), "%s%.*s", ECBFS_PREFIX, FMAP_STRLEN,
			 ecbfs->parent_area);
		ret = ecbfs_device_init(ecbfs_name, &base_offset, &size);
		if (ret != CB_SUCCESS || !size) {
			ERROR("Failed (%d) to initialize ecbfs_device for '%s'\n", ret,
			      ecbfs_name);
			return ret != CB_SUCCESS ? ret : CB_ERR;
		}
		ecbfs->cbd.dev.offset = base_offset;
		ecbfs->cbd.dev.size = size;
		ecbfs->cbd.dev.read = ecbfs_device_read;
	}

	if (dev_out)
		*dev_out = &ecbfs->cbd.dev;

	return CB_SUCCESS;
}
