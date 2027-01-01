










#include <stdio.h>
#include <stdbool.h>
#include "xemu/emutools.h"
#include "sdcontent.h"

int bmc_m65_351_sdcontent_handle(Uint32 size_in_blocks, const char *update_dir_path, int options) {
	if (options & SDCONTENT_HDOS_DIR_TOO)
		printf("[M65] i file di sistema solo nella SD del MEGA65: niente copie in MEGA65/hdos (voce 351)\n");
	return sdcontent_handle(size_in_blocks, update_dir_path, options & ~SDCONTENT_HDOS_DIR_TOO);
}
