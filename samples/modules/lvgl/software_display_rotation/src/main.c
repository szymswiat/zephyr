/*
 * Copyright (c) 2026 The Zephyr Project Contributors.
 * SPDX-License-Identifier: Apache-2.0
 *
 * LVGL UI for the Guition JC3248W535EN (AXS15231B panel): a centered blue
 * TEST button that rotates the UI by 90 degrees on each click. LVGL is
 * auto-initialized
 * (CONFIG_LV_Z_AUTO_INIT) and its timer handler runs on the system
 * workqueue (CONFIG_LV_Z_RUN_LVGL_ON_WORKQUEUE), so main() only builds the
 * UI and sets the backlight. Software display rotation for all angles is
 * applied in sw_rotation.c (see APP_ROTATION_DEG / sw_rot_flush_cb).
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <lvgl.h>

#ifdef CONFIG_AXS15231B
#include <zephyr/drivers/led.h>
#endif

#include "sw_rotation.h"

LOG_MODULE_REGISTER(main, CONFIG_LOG_DEFAULT_LEVEL);

#define BG_COLOR_PRIMARY   0x2B2B2B
#define BG_COLOR_SECONDARY 0x1B1B1B

static void test_btn_cb(lv_event_t *e)
{
	/* lv_display_get_rotation() returns the lv_display_rotation_t enum
	 * (0/1/2/3), not degrees; map it back to degrees before +90.
	 */
	uint16_t cur = (uint16_t)lv_display_get_rotation(lv_display_get_default());
	uint16_t deg = (cur * 90U + 90U) % 360U;

	app_set_rotation(deg);
}

int main(void)
{
	const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
	struct display_capabilities caps;

	if (!device_is_ready(display)) {
		LOG_ERR("display device not ready");
		return 0;
	}

	display_get_capabilities(display, &caps);
	LOG_INF("display %s: %ux%u, fmt=0x%02x, panel_orientation=%d, "
		"ui_rotation=%u deg",
		display->name, caps.x_resolution, caps.y_resolution, caps.current_pixel_format,
		(int)caps.current_orientation, APP_ROTATION_DEG);

	configure_rotation();

	lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(BG_COLOR_PRIMARY), 0);

	lv_obj_t *btn = lv_button_create(lv_screen_active());
	lv_obj_set_size(btn, 120, 60);
	lv_obj_align(btn, LV_ALIGN_CENTER, 0, 0);
	lv_obj_set_style_bg_color(btn, lv_color_hex(BG_COLOR_SECONDARY), 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);

	lv_obj_t *label = lv_label_create(btn);
	lv_label_set_text(label, "ROTATE");
	lv_obj_center(label);
	lv_obj_add_event_cb(btn, test_btn_cb, LV_EVENT_CLICKED, NULL);

#ifdef CONFIG_AXS15231B
	const struct device *backlight = DEVICE_DT_GET(DT_PARENT(DT_ALIAS(pwm_led0)));
	if (!device_is_ready(backlight) || led_set_brightness(backlight, 0U, 30) != 0) {
		LOG_WRN("backlight brightness not set via LED API");
	}
#endif

	LOG_INF("LVGL UI ready (TEST button; render buffer in PSRAM)");

	return 0;
}
