/*
 * Copyright (c) 2026 The Zephyr Project Contributors.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SOFTWARE_DISPLAY_ROTATION_LV_UTILS_H_
#define SOFTWARE_DISPLAY_ROTATION_LV_UTILS_H_

#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <lvgl.h>

/* Initial UI rotation in degrees (CW). All rotation is applied in
 * software (this module); the panel driver applies none in hardware.
 */
#define APP_ROTATION_DEG 0

/*
 * Configure display rotation in software for every angle (0/90/180/270):
 * sets lv_display_set_rotation() from APP_ROTATION_DEG and assigns the
 * unified sw_rot_flush_cb() for all angles. Called once from main().
 */
void configure_rotation(void);

/*
 * Change the UI rotation at runtime (no persistence: after reboot
 * APP_ROTATION_DEG applies again). Validates deg (0|90|180|270), applies
 * lv_display_set_rotation() + the unified flush callback and invalidates
 * the active screen to trigger a full redraw. Returns 0 on success,
 * -EINVAL for an unsupported angle.
 */
int app_set_rotation(uint16_t deg);

/*
 * Unified software-rotation flush callback, defined for ALL angles
 * (0/90/180/270). The frame is rotated into the physical 320x480 panel
 * layout via lv_draw_rotate() (into the static rot_phys_buf) using the
 * rotation taken literally from lv_display_get_rotation(disp) per the
 * LVGL docs; for 0 deg the render buffer is written out directly. The
 * doc-literal angle deliberately abandons the previously verified
 * inverted enum mapping; if a rotation of 270 renders 180-rotated on
 * hardware, the fallback is to feed lv_display_set_rotation() the
 * inverted enum (90<->270) in configure_rotation()/app_set_rotation()
 * (also flips LVGL's indev touch transform — re-verify touch).
 * Assigned internally by configure_rotation()/app_set_rotation().
 */
void sw_rot_flush_cb(lv_display_t *disp, const lv_area_t *area,
		     uint8_t *px_map);

#endif /* SOFTWARE_DISPLAY_ROTATION_LV_UTILS_H_ */
