// SPDX-License-Identifier: GPL-2.0+
/*
 * Power-on button combos carried over from the stock bootloader. Each needs
 * back + a preset held for COMBO_HOLD_MS:
 *
 *   back + preset1   boot the other A/B slot
 *   back + preset2   factory reset
 *
 * Factory reset only arms `factory_reset=1` in the saved env. The OS owns the
 * wipe: it clears the flag and reformats its data partition early in boot.
 * `factory_reset_combo=1` marks the request as ours, so the next boot can tell
 * it from one armed by the OS or over fastboot.
 */

#include <button.h>
#include <env.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <time.h>
#include <vsprintf.h>

#include "ab_slot.h"
#include "boot_combo.h"
#include "menu_ui.h"

#define COMBO_HOLD_MS	5000
#define COMBO_ERROR_MS	3000

struct boot_combo {
	const char *preset;
	const char *title;
	const char *prompt;
	const char *done;
	const char *failed;
	bool (*available)(void);	/* NULL means always */
	int (*apply)(void);
};

static int arm_factory_reset(void)
{
	int ret;

	ret = env_set("factory_reset_combo", "1");
	if (!ret)
		ret = env_set("factory_reset", "1");
	if (!ret)
		ret = env_save();
	if (ret) {
		env_set("factory_reset", NULL);
		env_set("factory_reset_combo", NULL);
	}
	return ret;
}

void boot_combo_drop_stale_reset(void)
{
	if (env_get_yesno("factory_reset_combo") != 1)
		return;

	if (env_get_yesno("factory_reset") == 1) {
		printf("FACTORY RESET: not handled by the OS, dropping it\n");
		env_set("factory_reset", NULL);
	}
	env_set("factory_reset_combo", NULL);
	if (env_save())
		printf("FACTORY RESET: could not save env\n");
}

static const struct boot_combo combos[] = {
	{
		.preset	= "preset1",
		.title	= "SWITCH SYSTEM SLOT",
		.prompt	= "Keep holding to start the other slot",
		.done	= "Switching to the other slot...",
		.failed	= "Could not switch. Nothing was changed.",
		.available = carthing_ab_can_swap,
		.apply	= carthing_ab_swap,
	},
	{
		.preset	= "preset2",
		.title	= "FACTORY RESET",
		.prompt	= "Keep holding to erase all data",
		.done	= "Reset requested. Starting up...",
		.failed	= "Could not reset. Nothing was erased.",
		.apply	= arm_factory_reset,
	},
};

static bool button_held(const char *label)
{
	struct udevice *dev;

	return !button_get_by_label(label, &dev) &&
	       button_get_state(dev) == BUTTON_ON;
}

static bool combo_held(const struct boot_combo *combo)
{
	return button_held("back") && button_held(combo->preset);
}

static void draw_combo(const char *title, const char *line, const char *hint)
{
	vc_clear();
	vc_at(VC_ROWS / 2 - 3, center_col(strlen(title)));
	vc_puts(title);
	vc_at(VC_ROWS / 2 - 1, center_col(strlen(line)));
	vc_puts(line);
	vc_at(VC_ROWS / 2 + 1, center_col(strlen(hint)));
	vc_puts(hint);
	vc_sync();
}

static bool confirm_hold(const struct boot_combo *combo)
{
	ulong start = get_timer(0);
	ulong elapsed;
	int shown = -1;
	char buf[VC_COLS + 1];

	while ((elapsed = get_timer(start)) < COMBO_HOLD_MS) {
		int left = DIV_ROUND_UP(COMBO_HOLD_MS - elapsed, 1000);

		if (!combo_held(combo))
			return false;

		if (left != shown) {
			snprintf(buf, sizeof(buf), "%s: %d", combo->prompt,
				 left);
			draw_combo(combo->title, buf, "Release to cancel");
			shown = left;
		}
		mdelay(10);
	}

	return combo_held(combo);
}

bool boot_combo_run(void)
{
	const struct boot_combo *combo = NULL;
	int i;

	for (i = 0; i < ARRAY_SIZE(combos); i++) {
		if (!combo_held(&combos[i]))
			continue;
		/* Two presets at once is ambiguous, so do neither. */
		if (combo)
			return false;
		combo = &combos[i];
	}
	if (!combo)
		return false;

	if (combo->available && !combo->available()) {
		printf("%s: not available\n", combo->title);
		return false;
	}

	menu_ui_begin();

	if (!confirm_hold(combo)) {
		printf("%s: cancelled\n", combo->title);
	} else if (combo->apply()) {
		printf("%s: could not save env\n", combo->title);
		draw_combo(combo->title, combo->failed, "");
		mdelay(COMBO_ERROR_MS);
	} else {
		printf("%s: applied\n", combo->title);
		draw_combo(combo->title, combo->done,
			   "You can release the buttons");
		return false;
	}

	vc_clear();
	return true;
}
