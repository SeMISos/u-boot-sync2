#include <config.h>
#include <dm.h>
#include <video.h>
#include <version.h>
#include <stdio.h>
#include <fdt_simplefb.h>
#include <fdt_support.h>
#include <linux/errno.h>
#include <linux/libfdt.h>
#include <linux/string.h>
#include <ipu_pixfmt.h>
#include <asm/mach-imx/video.h>
#include <asm/io.h>
#include "../../../drivers/video/imx/ipu_regs.h"
#include "sync2_panel.h"

struct display_info_t const displays[] = {
	{
		.di = 0,
		.pixfmt = IPU_PIX_FMT_RGB565,
		.mode = {
			.name = "SYNC2-DM8",
			.refresh = 60,
			.xres = 800,
			.yres = 480,
			.pixclock = 30075,
			.left_margin = 144,
			.right_margin = 62,
			.upper_margin = 30,
			.lower_margin = 10,
			.hsync_len = 50,
			.vsync_len = 5,
			.sync = 0,
			.vmode = FB_VMODE_NONINTERLACED,
		},
	},
};

size_t display_count = ARRAY_SIZE(displays);

static bool sync2_simplefb_handoff;

static void sync2_banner_border(int width, char corner)
{
	int i;

	printf("      %c", corner);
	for (i = 0; i < width; i++)
		putc('-');
	printf("%c\n", corner);
}

static void sync2_print_logo(void)
{
	const char *const lines[] = {
		"U-Boot for Ford SYNC 2",
		"// by SeMi",
		"Mainline: v" PLAIN_VERSION,
		"SYNC2: v" CFG_SYNC2_UBOOT_VERSION,
	};
	int width = 34;
	int i, len, left;

	for (i = 0; i < ARRAY_SIZE(lines); i++) {
		len = strlen(lines[i]) + 2;
		if (len > width)
			width = len;
	}

	puts("\n"
	     "       _   _       ____              _\n"
	     "      | | | |     | __ )  ___   ___ | |_\n"
	     "      | | | |_____|  _ \\ / _ \\ / _ \\| __|\n"
	     "      | |_| |_____| |_) | (_) | (_) | |_\n"
	     "       \\___/      |____/ \\___/ \\___/ \\__/\n\n");
	sync2_banner_border(width, '.');
	for (i = 0; i < ARRAY_SIZE(lines); i++) {
		if (i == 2)
			sync2_banner_border(width, '|');
		len = strlen(lines[i]);
		left = (width - len) / 2;
		printf("      |%*s%s%*s|\n", left, "", lines[i],
		       width - len - left, "");
	}
	sync2_banner_border(width, '\'');
	puts("\n");
}

int board_late_init(void)
{
	struct udevice *dev;
	struct video_priv *priv;
	int ret;

	ret = uclass_first_device_err(UCLASS_VIDEO, &dev);
	if (ret) {
		printf("SYNC2 display probe failed: %d\n", ret);
		return ret;
	}
	priv = dev_get_uclass_priv(dev);
	ret = video_sync(dev, true);
	printf("SYNC2 framebuffer: %dx%d, %d bpp, base=%p, sync=%d\n",
	       priv->xsize, priv->ysize, 1 << priv->bpix, priv->fb, ret);
	printf("SYNC2 IPU: enable=%08x current=%08x ready0=%08x ready1=%08x\n",
	       readl(IDMAC_CHA_EN(23)), readl(IPU_CHA_CUR_BUF(23)),
	       readl(IPU_CHA_BUF0_RDY(23)), readl(IPU_CHA_BUF1_RDY(23)));
	if (ret)
		return ret;
	ret = sync2_panel_enable();
	if (ret)
		printf("SYNC2 panel enable failed: %d\n", ret);
	sync2_print_logo();
	return 0;
}

int ft_board_setup(void *blob, struct bd_info *bd)
{
	int ret;

	sync2_simplefb_handoff = false;
	if (fdt_node_offset_by_compatible(blob, -1, "simple-framebuffer") < 0)
		return 0;
	if (!video_is_active())
		return -ENODEV;
	ret = fdt_simplefb_enable_and_mem_rsv(blob);
	if (ret)
		return ret;
	sync2_simplefb_handoff = true;
	puts("SYNC2: framebuffer handed to Linux simplefb\n");
	return 0;
}

void board_quiesce_devices(void)
{
	struct udevice *dev;
	int ret;

	if (sync2_simplefb_handoff)
		return;
	ret = uclass_first_device_err(UCLASS_VIDEO, &dev);
	if (ret) {
		printf("SYNC2 display shutdown probe failed: %d\n", ret);
		return;
	}
	ipuv3_fb_shutdown(dev);
}
