/*
 * Copyright (c) 2019 Jan Van Winkel <jan.van_winkel@dxplore.eu>
 *
 * Based on ST7789V sample:
 * Copyright (c) 2019 Marc Reilly
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/devicetree.h>

#include "display.h"

#if defined(CONFIG_LED) && DT_NODE_EXISTS(DT_NODELABEL(backlight_pwm))
#include <zephyr/drivers/led.h>
#endif

int main(void)
{
#if defined(CONFIG_LED) && DT_NODE_EXISTS(DT_NODELABEL(backlight_pwm))
	const struct device *backlight = DEVICE_DT_GET(DT_PARENT(DT_NODELABEL(backlight_pwm)));

	if (device_is_ready(backlight)) {
		(void)led_set_brightness(backlight, 0U, 30U);
	}
#endif

	return sample_display_draw();
}
