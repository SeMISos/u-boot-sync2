#include <dm.h>
#include <i2c.h>
#include <asm/gpio.h>
#include <asm/mach-imx/iomux-v3.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include "sync2_panel.h"

static void sync2_panel_pinmux(void)
{
	static const iomux_v3_cfg_t pads[] = {
		IOMUX_PAD(0x804, 0x3d8, 0, 0, 0, NO_PAD_CTRL),
		IOMUX_PAD(0x810, 0x3e4, 0, 0, 0, NO_PAD_CTRL),
		IOMUX_PAD(0x488, 0x0f4, 1, 0, 0, NO_PAD_CTRL),
		IOMUX_PAD(0x5e8, 0x1f8, 3, 0, 0, NO_PAD_CTRL),
		IOMUX_PAD(0x5ec, 0x1fc, 3, 0, 0, NO_PAD_CTRL),
		IOMUX_PAD(0x72c, 0x32c, 0, 0, 0, NO_PAD_CTRL),
		IOMUX_PAD(0x734, 0x330, 0, 0, 0, NO_PAD_CTRL),
	};
	int i;

	imx_iomux_v3_setup_multiple_pads(pads, ARRAY_SIZE(pads));
	for (i = 0; i < 16; ++i)
		imx_iomux_v3_setup_pad(IOMUX_PAD(0x6cc + 4 * i,
					0x2cc + 4 * i, 0, 0, 0, NO_PAD_CTRL));
}

int sync2_panel_enable(void)
{
	struct gpio_desc gpio[3];
	struct udevice *chip;
	ofnode node = ofnode_path("/sync2-panel");
	u8 status[6];
	u8 command[2];
	int ret;
	int i;

	sync2_panel_pinmux();
	for (i = 0; i < ARRAY_SIZE(gpio); ++i) {
		ret = gpio_request_by_name_nodev(node, "control-gpios", i,
						&gpio[i], GPIOD_IS_OUT);
		if (ret)
			goto release;
	}
	ret = dm_gpio_set_value(&gpio[0], 1);
	if (ret)
		goto power_off;
	mdelay(10);
	ret = dm_gpio_set_value(&gpio[1], 1);
	if (ret)
		goto power_off;
	mdelay(200);
	ret = i2c_get_chip_for_busnum(3, 0x38, 0, &chip);
	if (ret)
		goto power_off;
	ret = dm_i2c_read(chip, 0, status, sizeof(status));
	if (ret)
		goto power_off;
	printf("SYNC2 panel detect: %02x %02x %02x %02x %02x %02x\n",
	       status[0], status[1], status[2], status[3], status[4], status[5]);
	if ((status[5] & 7) != 2) {
		ret = -ENODEV;
		goto power_off;
	}
	command[0] = 2;
	command[1] = 0;
	ret = dm_i2c_write(chip, 0, command, sizeof(command));
	if (ret)
		goto power_off;
	ret = dm_gpio_set_value(&gpio[2], 1);
	if (ret)
		goto power_off;
	command[0] = 1;
	command[1] = 200;
	ret = dm_i2c_write(chip, 0, command, sizeof(command));
	if (ret)
		goto power_off;
	puts("SYNC2 DM8 panel power/backlight enabled\n");
	return 0;

power_off:
	dm_gpio_set_value(&gpio[2], 0);
	dm_gpio_set_value(&gpio[1], 0);
	dm_gpio_set_value(&gpio[0], 0);
release:
	while (i-- > 0)
		dm_gpio_free(NULL, &gpio[i]);
	return ret;
}
