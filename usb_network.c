#include <stdbool.h>
#include <stdint.h>

#include "tusb.h"
#include "class/net/net_device.h"

uint8_t tud_network_mac_address[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

void
tud_network_init_cb(void)
{
}

bool
tud_network_recv_cb(const uint8_t *src, uint16_t size)
{
	(void)src;
	(void)size;
	return true;
}

uint16_t
tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg)
{
	(void)dst;
	(void)ref;
	(void)arg;
	return 0;
}
