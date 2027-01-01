










#include "xemu/emutools.h"
#include "xemu/cia6526.h"
#include "io_mapper.h"
#include "hypervisor.h"
#include "configdb.h"
#include "vic4.h"

#ifndef M65_511
#define M65_511 1
#endif

void bmc_m65_511_open_frame_access(void)
{
#if M65_511
	const int ntsc = (vic_registers[0x6F] & 0x80) ? 1 : 0;

	if (ntsc != videostd_id)
		vic_registers[0x6F] = (Uint8)((vic_registers[0x6F] & 0xC0) | (ntsc ? 7 : 0));
#endif
	vic4_open_frame_access();
}


void bmc_m65_511_standard(const int ntsc)
{
	configdb.videostd = ntsc ? 1 : 0;
	vic4_set_videostd(configdb.videostd, "System Mode");
	if (ntsc) {
		cia1.CRA &= 0x7F;
		cia2.CRA &= 0x7F;
	} else {
		cia1.CRA |= 0x80;
		cia2.CRA |= 0x80;
	}
}



int bmc_m65_511_macchina(void)
{
	return in_hypervisor || videostd_id > 1 ? -1 : videostd_id;
}
