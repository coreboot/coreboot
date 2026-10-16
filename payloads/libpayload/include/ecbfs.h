/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef _ECBFS_H_
#define _ECBFS_H_

#include <cbfs_glue.h>
#include <commonlib/bsd/cb_err.h>
#include <commonlib/bsd/cbfs_mdata.h>
#include <commonlib/bsd/cbfs_serialized.h>
#include <stddef.h>
#include <stdint.h>

/**********************************************************************************************
 *                             EXTERNAL PAYLOAD BACKEND CALLBACKS                             *
 **********************************************************************************************/

/**
 * Initialize the extended CBFS boot media device for a given ECBFS area.
 *
 * This function must be implemented by payloads that enable CONFIG_LP_ECBFS,
 * and it must be idempotent.
 *
 * @param ecbfs_area_name Name of the extended CBFS area (e.g. "ECBFS_FW_MAIN_A").
 * @param base_offset_out Output pointer to receive the base byte offset of the ECBFS area
 *                        on the secondary storage device.
 * @param size_out Output pointer to receive the size in bytes of the ECBFS area.
 *
 * @returns CB_SUCCESS on success, or an error code on failure.
 */
enum cb_err ecbfs_device_init(const char *ecbfs_area_name, size_t *base_offset_out,
			      size_t *size_out);

/**
 * Read data from the extended CBFS boot device.
 *
 * This function must be implemented by payloads that enable CONFIG_LP_ECBFS.
 *
 * @param buf The output buffer to which the data should be written.
 * @param offset Absolute offset in bytes on the extended boot device (base_offset + file_offset).
 *               Not aligned.
 * @param size Number of bytes to read. Not aligned.
 *
 * @returns Number of bytes read into the buffer, or a negative value on error.
 */
ssize_t ecbfs_device_read(void *buf, size_t offset, size_t size);

/**********************************************************************************************
 *                                      INTERNAL HELPER                                       *
 **********************************************************************************************/

/**
 * Look up a file in the extended CBFS associated with a parent CBFS region.
 *
 * Internal helper meant only to be called by libcbfs/cbfs.c. Payloads should
 * not call this directly and should use the standard <cbfs.h> APIs instead.
 *
 * @param area Optional FMAP area name of the parent CBFS region (if NULL,
 *             located via FMAP using the active RW CBFS offset and size).
 * @param name Name of the file to look up.
 * @param mdata Output buffer for the matched file's metadata.
 * @param data_offset Output pointer for the file data offset within the extended CBFS.
 * @param dev_out Output pointer for the extended CBFS device descriptor.
 *
 * @returns CB_SUCCESS on success, or an error code on failure.
 */
enum cb_err ecbfs_lookup(const char *area, const char *name,
			 union cbfs_mdata *mdata, size_t *data_offset,
			 cbfs_dev_t *dev_out);

#endif /* _ECBFS_H_ */
