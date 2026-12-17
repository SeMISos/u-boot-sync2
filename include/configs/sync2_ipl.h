#ifndef SYNC2_IPL_CONFIG_H
#define SYNC2_IPL_CONFIG_H

#include <configs/mx51evk.h>

#define CFG_SYNC2_UBOOT_VERSION "0.1.0"

#undef CFG_MXC_UART_BASE
#define CFG_MXC_UART_BASE UART3_BASE

#undef PHYS_SDRAM_1_SIZE
#define PHYS_SDRAM_1_SIZE (256 * 1024 * 1024)

#undef CFG_EXTRA_ENV_SETTINGS
#define CFG_EXTRA_ENV_SETTINGS \
	"stdin=serial\0" \
	"stdout=serial,vidconsole\0" \
	"stderr=serial,vidconsole\0"

#endif
