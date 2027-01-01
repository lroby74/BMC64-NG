
#ifndef BMC_CMAC_H
#define BMC_CMAC_H

#include <stddef.h>
#include <stdint.h>

struct bmc_cmac {
	uint32_t w[44];
	uint8_t mac[16];
	uint8_t resto[16];
	size_t n;
	uint64_t da;
};


extern uint64_t (*bmc_cmac_orologio)(void);
extern uint64_t bmc_cmac_us;

void bmc_cmac_inizia(struct bmc_cmac *c, const uint8_t chiave[16]);
void bmc_cmac_pezzo(struct bmc_cmac *c, const uint8_t *p, size_t quanti);
void bmc_cmac_finisce(struct bmc_cmac *c, uint8_t mac[16]);

#endif
