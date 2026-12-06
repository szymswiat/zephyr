.. _software_display_rotation_sample:

Software display rotation
#########################

Overview
********

This sample demonstrates **software** display rotation with LVGL.

The LVGL SW renderer does not apply the display-rotation transform when
drawing, so the UI is rendered in the logical (axis-swapped) 480x320
layout for 90/270 degrees and the flush callback
(:file:`src/sw_rotation.c`, ``sw_rot_flush_cb``) rotates the rendered frame
into the physical 320x480 panel layout with :c:func:`lv_draw_rotate`
before :c:func:`display_write` (for 0 degrees the render buffer is
written out directly). One unified flush callback handles all angles
(0/90/180/270).

Touch follows the rotation: the LVGL input glue maps raw panel
coordinates through :c:func:`lv_display_rotate_point` (the inverse of the
rotation transform) on every read, so touch tracks the current rotation
automatically.

Runtime rotation changes (no persistence; after a reboot the initial
angle is 0) are available in
two ways: the centered ROTATE button rotates the UI by 90 degrees on every
click, and the shell command sets the angle directly::

    disp rotation <0|90|180|270>

Building and running
********************

Build for a board with a display::

    west build -b <board> zephyr/samples/modules/lvgl/software_display_rotation

References
**********

- :ref:`LVGL sample <lvgl-sample>` for the general LVGL setup on Zephyr.
