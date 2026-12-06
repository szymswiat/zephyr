/*
 * Copyright (c) 2026 The Zephyr Project Contributors.
 * SPDX-License-Identifier: Apache-2.0
 *
 * Software rotation in the flush path. The LVGL SW renderer does not apply
 * the matrix-rotation transform when drawing, so the UI is rendered in the
 * logical (swapped) 480x320 layout for 90/270 (identical buffer) and the
 * flush callback rotates it into the physical 320x480 panel layout with
 * lv_draw_rotate() (the LVGL-doc-prescribed helper; byte-identical to the
 * previously hardware-verified manual transposes).
 *
 * Unified path: ONE flush callback (sw_rot_flush_cb) handles all angles
 * (0/90/180/270). The rotation passed to lv_draw_rotate() is taken
 * literally from lv_display_get_rotation(disp) per the LVGL docs — the
 * previously verified inverted mapping (270 <-> LV_DISPLAY_ROTATION_90)
 * is deliberately abandoned.
 *
 * Touch is single-sourced in LVGL as well: the display driver reports
 * DISPLAY_ORIENTATION_NORMAL, so the LVGL input glue passes raw panel
 * coordinates through untouched and lv_display_rotate_point() (the
 * exact inverse of the lv_draw_rotate() transform above) maps them into
 * the rotated UI on every indev read - touch tracks runtime rotation
 * (app_set_rotation() / "disp rotation") automatically. Remaining
 * hardware-verification item: absolute orientation (whether
 * APP_ROTATION_DEG=90 matches the intended panel mounting); if wrong,
 * change the APP_ROTATION_DEG value - touch follows the same enum, so
 * touch/UI consistency is unaffected.
 *
 * 180 deg also goes through lv_draw_rotate() into rot_phys_buf (dest must
 * differ from src; the in-place flip of the previous sw_rot180_flush_cb is
 * gone). rot_phys_buf is allocated unconditionally for all angles.
 *
 * All rotation angles are handled here in software; the panel driver
 * applies no hardware rotation. Runtime rotation changes (no persistence:
 * after reboot APP_ROTATION_DEG applies again) are available via
 * app_set_rotation() and the "disp rotation" shell command.
 */

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <zephyr/shell/shell.h>
#include <stdlib.h>
#include <lvgl.h>

#include "sw_rotation.h"

LOG_MODULE_REGISTER(sw_rotation, CONFIG_LOG_DEFAULT_LEVEL);

#define PHYSICAL_W 320U
#define PHYSICAL_H 480U
#define N_PIXELS (PHYSICAL_W * PHYSICAL_H)

/*
 * Physical-layout flush target (300 KB in PSRAM, .lvgl_buf ->
 * ext_dram_seg). Allocated unconditionally: used for every angle except
 * 0, where the render buffer is written out directly.
 */
static uint8_t rot_phys_buf[N_PIXELS * 2]
	Z_GENERIC_SECTION(.lvgl_buf) __aligned(32);

/* Full-frame descriptor: the AXS15231B QSPI panel has no row-address
 * window (CASET only), so LVGL always flushes whole frames
 * (CONFIG_LV_Z_FULL_REFRESH=y).
 */
static struct display_buffer_descriptor full_frame_desc = {
	.width = PHYSICAL_W,
	.height = PHYSICAL_H,
	.pitch = PHYSICAL_W,
	.buf_size = N_PIXELS * 2,
};

/*
 * Unified flush callback for all angles. For 0 the render buffer (320
 * wide, naturally aligned RGB565) is written out directly; for 90/270 the
 * render buffer is 480 wide (naturally aligned) and for 180 it is 320
 * wide; all rotated variants are rotated by lv_draw_rotate() into
 * rot_phys_buf using the rotation exactly as reported by
 * lv_display_get_rotation() (doc-literal).
 */
void sw_rot_flush_cb(lv_display_t *disp, const lv_area_t *area,
		     uint8_t *px_map)
{
	lv_color_format_t cf = lv_display_get_color_format(disp);
	lv_display_rotation_t rotation = lv_display_get_rotation(disp);
	uint8_t *dst = px_map;

	if (rotation != LV_DISPLAY_ROTATION_0) {
		/* lv_draw_rotate() supports only plain RGB565; this panel
		 * renders byte-swapped RGB565 (RGB_565X), but rotating raw
		 * 16-bit pixels is byte-order-agnostic, so normalize the
		 * format for the rotate call (bpp/stride unchanged).
		 */
		if (cf == LV_COLOR_FORMAT_RGB565_SWAPPED) {
			cf = LV_COLOR_FORMAT_RGB565;
		}
		dst = rot_phys_buf;
		lv_draw_rotate(px_map, rot_phys_buf,
			       lv_area_get_width(area), lv_area_get_height(area),
			       lv_draw_buf_width_to_stride(lv_area_get_width(area), cf),
			       lv_draw_buf_width_to_stride(PHYSICAL_W, cf),
			       rotation, cf);
	}

	display_write(DEVICE_DT_GET(DT_CHOSEN(zephyr_display)), 0, 0,
		      &full_frame_desc, dst);
	lv_display_flush_ready(disp);
}

static void apply_rotation_enum(lv_display_t *lvdisp, uint16_t deg)
{
	lv_display_rotation_t rot;

	switch (deg) {
	case 0:
		rot = LV_DISPLAY_ROTATION_0;
		break;
	case 90:
		rot = LV_DISPLAY_ROTATION_90;
		break;
	case 180:
		rot = LV_DISPLAY_ROTATION_180;
		break;
	default:
		rot = LV_DISPLAY_ROTATION_270;
		break;
	}

	lv_display_set_rotation(lvdisp, rot);
	lv_display_set_flush_cb(lvdisp, sw_rot_flush_cb);
}

void configure_rotation(void)
{
	lv_display_t *lvdisp = lv_display_get_default();

	apply_rotation_enum(lvdisp, APP_ROTATION_DEG);
	LOG_INF("LVGL software rotation: %u deg (doc-literal angle; logical "
		"res %ux%u)", APP_ROTATION_DEG,
		lv_display_get_horizontal_resolution(lvdisp),
		lv_display_get_vertical_resolution(lvdisp));
}

int app_set_rotation(uint16_t deg)
{
	lv_display_t *lvdisp;

	if (deg != 0 && deg != 90 && deg != 180 && deg != 270) {
		return -EINVAL;
	}

	lvdisp = lv_display_get_default();
	apply_rotation_enum(lvdisp, deg);
	/* lv_display_set_rotation() only updates disp->rotation and the
	 * resolution, it does not trigger a redraw. With
	 * CONFIG_LV_Z_FULL_REFRESH=y the next frame is full-frame anyway,
	 * so one invalidate suffices.
	 */
	lv_obj_invalidate(lv_screen_active());
	LOG_INF("rotation set to %u deg", deg);

	return 0;
}

#if defined(CONFIG_SHELL)
static int cmd_disp_rotation(const struct shell *sh, size_t argc, char **argv)
{
	uint16_t deg = (uint16_t)strtoul(argv[1], NULL, 10);
	int ret = app_set_rotation(deg);

	if (ret != 0) {
		shell_error(sh, "invalid rotation %s (use 0|90|180|270)",
			    argv[1]);
	}

	return ret;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_disp,
	SHELL_CMD_ARG(rotation, NULL, "Set UI rotation (0|90|180|270), no "
		      "persistence", cmd_disp_rotation, 1, 1),
	SHELL_SUBCMD_SET_END
);
SHELL_CMD_REGISTER(disp, &sub_disp, "Display commands", NULL);
#endif /* CONFIG_SHELL */
