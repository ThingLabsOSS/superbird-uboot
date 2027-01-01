/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef _SPOTIFY_CARTHING_AB_SLOT_H
#define _SPOTIFY_CARTHING_AB_SLOT_H

#include <linux/types.h>

/* True if the other slot has a boot partition holding a boot config. */
bool carthing_ab_can_swap(void);

/*
 * Select the other slot for this and later boots, with a full try budget.
 * On a failed save the current slot stays selected. Returns 0 on success.
 */
int carthing_ab_swap(void);

#endif /* _SPOTIFY_CARTHING_AB_SLOT_H */
