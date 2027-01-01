/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef _SPOTIFY_CARTHING_BOOT_COMBO_H
#define _SPOTIFY_CARTHING_BOOT_COMBO_H

#include <linux/types.h>

/*
 * Drop a factory reset that the combo armed on an earlier boot and the OS
 * never consumed. Otherwise an OS without reset support would leave it armed
 * until an update that adds support wipes the device. Call once per boot,
 * before boot_combo_run().
 */
void boot_combo_drop_stale_reset(void);

/*
 * Returns true if a combo screen was drawn but nothing was applied, so the
 * caller should restore the splash.
 */
bool boot_combo_run(void);

#endif /* _SPOTIFY_CARTHING_BOOT_COMBO_H */
