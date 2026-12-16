/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef FALLBACK_H
#define FALLBACK_H

/** This is called right before loading the payload and dispatches everything
  * that needs to be done right when coreboot has booted successfully. It
  * defines policy and not implementation detail.
  */
void boot_successful(void);


/* The following functions are implemented by a platform specific driver. And
 * should not contain policy decisions, but are considered implementation detail.
 */

/** Count this boot into the number of attempts. Decide whether to raise a
  * recovery/fallback condition, and return whether to do a normal boot.
  */
int do_normal_boot(void);

/** Resets the attempt counter if no recover/fallback condition is latched. */
void set_boot_successful(void);

#endif /* FALLBACK_H */
