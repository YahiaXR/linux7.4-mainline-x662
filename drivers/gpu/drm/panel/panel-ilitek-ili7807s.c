// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

struct panel_desc {
	const struct drm_display_mode *mode;
	unsigned int lanes;
	enum mipi_dsi_pixel_format format;
	unsigned long mode_flags;
	void (*init)(struct mipi_dsi_multi_context *dsi_ctx);
};

struct ili7807s {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	const struct panel_desc *desc;

	struct regulator_bulk_data *supplies;
	struct gpio_desc *reset_gpio;
};

static const struct regulator_bulk_data ili7807s_supplies[] = {
	{ .supply = "vddi" },
	{ .supply = "avdd" },
	{ .supply = "avee" },
};

static inline struct ili7807s *to_ili7807s(struct drm_panel *panel)
{
	return container_of(panel, struct ili7807s, panel);
}

static void ili7807s_reset(struct ili7807s *ctx)
{
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(10000, 11000);
}

static void dlc0697_init_sequence(struct mipi_dsi_multi_context *dsi_ctx)
{
	mipi_dsi_dcs_soft_reset_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 120);

	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x00);
	mipi_dsi_dcs_set_tear_on_multi(dsi_ctx, MIPI_DSI_DCS_TEAR_MODE_VBLANK);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, MIPI_DCS_SET_CABC_MIN_BRIGHTNESS, 0x09, 0x99);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, MIPI_DCS_WRITE_CONTROL_DISPLAY, 0x24);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, MIPI_DCS_WRITE_POWER_SAVE, 0x01);
	mipi_dsi_dcs_set_display_brightness_multi(dsi_ctx, 0x1fff);

	mipi_dsi_dcs_exit_sleep_mode_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 120);

	mipi_dsi_dcs_set_display_on_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 20);
}

static void txd_boe_x662b_init_sequence(struct mipi_dsi_multi_context *dsi_ctx)
{
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x00, 0x41);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x01, 0x42);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x02, 0x42);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x03, 0x2f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x04, 0xc3);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x05, 0x03);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x06, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x07, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x09, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x0a, 0x73);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x0b, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x0c, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x0e, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x16, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x17, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x18, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x19, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x1a, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x1c, 0x09);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x31, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x32, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x33, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x34, 0x08);
	mipi_dsi_dcs_set_tear_on_multi(dsi_ctx, MIPI_DSI_DCS_TEAR_MODE_VBLANK);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x36, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x37, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x38, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x39, 0x1b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x3a, 0x1a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x3b, 0x19);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x3c, 0x18);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x3d, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x3e, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x3f, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x40, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x41, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x42, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x43, 0x2e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x44, 0x2f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x45, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x46, 0x34);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x47, 0x35);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x48, 0x36);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x49, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4a, 0x29);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4b, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4c, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4d, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4e, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4f, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x50, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x51, 0x1b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x52, 0x1a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x53, 0x19);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x54, 0x18);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x55, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x56, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x57, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x58, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x59, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5a, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5b, 0x2e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5c, 0x2f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5d, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5e, 0x34);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5f, 0x35);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x60, 0x36);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x61, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x62, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x63, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x64, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x65, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x66, 0x14);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x67, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x68, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x69, 0x18);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6a, 0x19);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6b, 0x1a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6c, 0x1b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6d, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6e, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x70, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x71, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x72, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x73, 0x2e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x74, 0x2f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x75, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x76, 0x34);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x77, 0x35);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x78, 0x36);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x79, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7a, 0x29);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7b, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7c, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7d, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7e, 0x14);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7f, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x80, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x81, 0x18);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x82, 0x19);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x83, 0x1a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x84, 0x1b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x85, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x86, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x87, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x88, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x89, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8a, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8b, 0x2e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8c, 0x2f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8d, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8e, 0x34);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8f, 0x35);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x90, 0x36);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa0, 0x43);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa1, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa2, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa3, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa4, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa5, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa6, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa7, 0x40);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xa8, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb0, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb1, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb2, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb3, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc5, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc6, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc7, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc8, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc9, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xca, 0x71);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd1, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd2, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd3, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd4, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd5, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd6, 0x21);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd7, 0x03);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd8, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd9, 0x24);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xda, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xdb, 0x09);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xdc, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xdd, 0xc4);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xde, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xdf, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe0, 0x40);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe1, 0x48);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe2, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe3, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe4, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe5, 0x09);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe6, 0x21);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xed, 0x55);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xef, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x24);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x54);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x40, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x41, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x42, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x43, 0x36);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x53, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x1b, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x36, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x46, 0x11);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x47, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4f, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x76, 0x13);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x80, 0x32);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5b, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf9, 0x34);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x06, 0x6b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x08, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x0e, 0x22);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x0f, 0x1e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb7, 0xcf);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb8, 0x45);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xba, 0x74);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xbd, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x1f, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x20, 0x88);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x61, 0xcb);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x72, 0x60);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x74, 0x56);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x76, 0x58);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7a, 0x50);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7b, 0x7e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x7c, 0x7e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x46, 0x45);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x47, 0x55);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb5, 0x45);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb7, 0x55);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc6, 0x1b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x56, 0xff);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc0, 0x68);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc1, 0x19);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x13, 0x13);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x03, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x07, 0x4c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x12, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe0, 0x00, 0x00, 0x19, 0x41, 0x00, 0x7d, 0xa7, 0xc9, 0x14, 0xff, 0x29, 0x6a, 0x25, 0x9d, 0xea, 0x28, 0x2a, 0x66, 0xad, 0xd9, 0x3f, 0x0e, 0x39, 0x64, 0x3f, 0x82, 0xa6, 0xce, 0x0f, 0xd5, 0xd9);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe1, 0x00, 0x00, 0x19, 0x41, 0x00, 0x7d, 0xa7, 0xc9, 0x14, 0xff, 0x29, 0x6a, 0x25, 0x9d, 0xea, 0x28, 0x2a, 0x66, 0xad, 0xd9, 0x3f, 0x0e, 0x39, 0x64, 0x3f, 0x82, 0xa6, 0xce, 0x0f, 0xd5, 0xd9);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x0b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x94, 0x88);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x95, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x96, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x97, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x98, 0xcb);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x99, 0xcb);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x9a, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x9b, 0xbb);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x9c, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x9d, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x9e, 0xa8);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x9f, 0xa8);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xaa, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xab, 0xe0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x0c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x80, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x81, 0x2c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x82, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x83, 0x34);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x0e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x00, 0xa3);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x02, 0x0f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x04, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0xcc);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb0, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb3, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb4, 0x33);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xbd, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x13, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc0, 0x12);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc1, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x41, 0x16);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x43, 0x16);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x40, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x45, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x46, 0xa6);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x47, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x49, 0x28);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc8, 0x62);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc9, 0x62);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4d, 0xc3);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x50, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x4b, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x05, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe0, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe2, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe3, 0x36);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe5, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x1e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc9, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc0, 0x1f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc1, 0x1d);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc2, 0x41);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0x41);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc4, 0x1a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc7, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0x78, 0x07, 0x00);
	mipi_dsi_dcs_exit_sleep_mode_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 80);
	mipi_dsi_dcs_set_display_on_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 10);
	mipi_dsi_dcs_set_tear_on_multi(dsi_ctx, MIPI_DSI_DCS_TEAR_MODE_VBLANK);
}

static int ili7807s_on(struct ili7807s *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	ctx->desc->init(&dsi_ctx);

	return dsi_ctx.accum_err;
}

static int ili7807s_off(struct ili7807s *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 20);

	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);

	return dsi_ctx.accum_err;
}

static int ili7807s_prepare(struct drm_panel *panel)
{
	struct ili7807s *ctx = to_ili7807s(panel);
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(ili7807s_supplies), ctx->supplies);
	if (ret < 0) {
		dev_err(ctx->panel.dev, "failed to enable regulators: %d\n", ret);
		return ret;
	}

	msleep(20);

	ili7807s_reset(ctx);

	ret = ili7807s_on(ctx);
	if (ret < 0) {
		dev_err(ctx->panel.dev, "failed to initialise panel: %d\n", ret);
		goto err;
	}

	return 0;

err:
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);

	regulator_bulk_disable(ARRAY_SIZE(ili7807s_supplies), ctx->supplies);
	return ret;
}

static int ili7807s_unprepare(struct drm_panel *panel)
{
	struct ili7807s *ctx = to_ili7807s(panel);
	int ret;

	ret = ili7807s_off(ctx);
	if (ret < 0)
		dev_err(ctx->panel.dev, "failed to disable panel: %d\n", ret);

	gpiod_set_value_cansleep(ctx->reset_gpio, 1);

	regulator_bulk_disable(ARRAY_SIZE(ili7807s_supplies), ctx->supplies);

	return 0;
}

static int ili7807s_get_modes(struct drm_panel *panel,
			      struct drm_connector *connector)
{
	struct ili7807s *ctx = to_ili7807s(panel);

	return drm_connector_helper_get_modes_fixed(connector, ctx->desc->mode);
}

static const struct drm_panel_funcs ili7807s_panel_funcs = {
	.prepare = ili7807s_prepare,
	.unprepare = ili7807s_unprepare,
	.get_modes = ili7807s_get_modes,
};

static int ili7807s_bl_update_status(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);
	int ret;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return ret;
}

static const struct backlight_ops ili7807s_bl_ops = {
	.update_status = ili7807s_bl_update_status,
};

static struct backlight_device *ili7807s_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type           = BACKLIGHT_RAW,
		.brightness     = 0x3fff,
		.max_brightness = 0x3fff,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev, dsi,
					      &ili7807s_bl_ops, &props);
}

static const struct drm_display_mode dlc0697_mode = {
	.clock = (1080 + 18 + 2 + 16) * (1920 + 26 + 4 + 20) * 60 / 1000,

	.hdisplay    = 1080,
	.hsync_start = 1080 + 18,
	.hsync_end   = 1080 + 18 + 2,
	.htotal      = 1080 + 18 + 2 + 16,

	.vdisplay    = 1920,
	.vsync_start = 1920 + 26,
	.vsync_end   = 1920 + 26 + 4,
	.vtotal      = 1920 + 26 + 4 + 20,

	.width_mm  = 87,
	.height_mm = 154,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

static const struct panel_desc dlc0697_desc = {
	.mode       = &dlc0697_mode,
	.lanes      = 4,
	.format     = MIPI_DSI_FMT_RGB888,
	.mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST,
	.init       = dlc0697_init_sequence,
};

static const struct drm_display_mode txd_boe_x662b_mode = {
	.clock = (1080 + 30 + 2 + 27) * (2408 + 30 + 4 + 30) * 60 / 1000,

	.hdisplay    = 1080,
	.hsync_start = 1080 + 30,
	.hsync_end   = 1080 + 30 + 2,
	.htotal      = 1080 + 30 + 2 + 27,

	.vdisplay    = 2408,
	.vsync_start = 2408 + 30,
	.vsync_end   = 2408 + 30 + 4,
	.vtotal      = 2408 + 30 + 4 + 30,

	.width_mm  = 68,
	.height_mm = 152,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

static const struct panel_desc txd_boe_x662b_desc = {
	.mode       = &txd_boe_x662b_mode,
	.lanes      = 4,
	.format     = MIPI_DSI_FMT_RGB888,
	.mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST,
	.init       = txd_boe_x662b_init_sequence,
};

static int ili7807s_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct panel_desc *desc;
	struct ili7807s *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct ili7807s, panel,
				   &ili7807s_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	desc = of_device_get_match_data(dev);
	ctx->desc = desc;

	ret = devm_regulator_bulk_get_const(dev, ARRAY_SIZE(ili7807s_supplies),
					    ili7807s_supplies, &ctx->supplies);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to get regulators\n");

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "failed to get reset gpio\n");

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes      = desc->lanes;
	dsi->format     = desc->format;
	dsi->mode_flags = desc->mode_flags | MIPI_DSI_MODE_LPM;

	ctx->panel.prepare_prev_first = true;

	ret = drm_panel_of_backlight(&ctx->panel);
	if (ret)
		return ret;

	if (!ctx->panel.backlight) {
		ctx->panel.backlight = ili7807s_create_backlight(dsi);
		if (IS_ERR(ctx->panel.backlight))
			return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
					     "failed to create backlight\n");
	}

	ret = devm_drm_panel_add(dev, &ctx->panel);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to add panel\n");

	return devm_mipi_dsi_attach(dev, dsi);
}

static const struct of_device_id ili7807s_of_match[] = {
	{ .compatible = "dlc,dlc0697", .data = &dlc0697_desc },
	{ .compatible = "txd,ili7807s-x662", .data = &txd_boe_x662b_desc },
	{ }
};
MODULE_DEVICE_TABLE(of, ili7807s_of_match);

static struct mipi_dsi_driver ili7807s_dsi_driver = {
	.probe  = ili7807s_probe,
	.driver = {
		.name           = "panel-ilitek-ili7807s",
		.of_match_table = ili7807s_of_match,
	},
};
module_mipi_dsi_driver(ili7807s_dsi_driver);

MODULE_AUTHOR("Arpit Saini <arpit.saini@oss.qualcomm.com>");
MODULE_DESCRIPTION("Panel driver for Ilitek ILI7807S LCD DSI panel");
MODULE_LICENSE("GPL");
