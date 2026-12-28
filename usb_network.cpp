#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "tusb.h"
#include "class/net/net_device.h"

#include "lwip/etharp.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "netif/ethernet.h"

#include "usb_network.h"

#define NET_MTU     1500
#define TX_QUEUE_LEN 8

/* Hard-coded mac addresses for the host and MCU */
uint8_t              tud_network_mac_address[6]             = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};   // follow type as defined elsewhere
static const uint8_t tud_device_mac_address[ETH_HWADDR_LEN] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x02};

static struct netif netif_data;
static bool link_up;

static struct pbuf *tx_queue[TX_QUEUE_LEN];
static uint8_t tx_head;
static uint8_t tx_count;

static void
tx_queue_clear(void)
{
	while (tx_count > 0) {
		pbuf_free(tx_queue[tx_head]);
		tx_head = (tx_head + 1) % TX_QUEUE_LEN;
		tx_count--;
	}
}

static err_t
linkoutput(struct netif *netif, struct pbuf *p)
{
	(void)netif;
	if (tx_count == TX_QUEUE_LEN) {
		return ERR_MEM;
	}
	tx_queue[(tx_head + tx_count) % TX_QUEUE_LEN] = p;
	pbuf_ref(p);
	tx_count++;
	return ERR_OK;
}

static err_t
netif_init_cb(struct netif *netif)
{
	netif->name[0] = 'e';
	netif->name[1] = '0';
	netif->mtu = NET_MTU;
	netif->hwaddr_len = ETH_HWADDR_LEN;
	memcpy(netif->hwaddr, tud_device_mac_address, ETH_HWADDR_LEN);
	netif->output = etharp_output;
	netif->linkoutput = linkoutput;
	netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;
	return ERR_OK;
}

void
usb_network_init(void)
{
	ip4_addr_t ipaddr, netmask, gw;
	IP4_ADDR(&ipaddr, 192, 168, 7, 1);
	IP4_ADDR(&netmask, 255, 255, 255, 0);
	IP4_ADDR(&gw, 0, 0, 0, 0);

	netif_add(&netif_data, &ipaddr, &netmask, &gw, NULL, netif_init_cb, ethernet_input);
	netif_set_default(&netif_data);
	netif_set_up(&netif_data);
}

void
usb_network_task(void)
{
	if (tud_mounted() && !link_up) {
		link_up = true;
		netif_set_link_up(&netif_data);
		tud_network_link_state(0, true);
	} else if (!tud_mounted() && link_up) {
		link_up = false;
		netif_set_link_down(&netif_data);
	}

	while (tx_count > 0 && tud_network_can_xmit(tx_queue[tx_head]->tot_len)) {
		struct pbuf *p = tx_queue[tx_head];
		tx_head = (tx_head + 1) % TX_QUEUE_LEN;
		tx_count--;
		tud_network_xmit(p, 0);
	}
}

void
tud_network_init_cb(void)
{
	tx_queue_clear();
}

bool
tud_network_recv_cb(const uint8_t *src, uint16_t size)
{
	struct pbuf *p = pbuf_alloc(PBUF_RAW, size, PBUF_POOL);
	if (p != NULL) {
		pbuf_take(p, src, size);
		netif_data.input(p, &netif_data);
	}
	tud_network_recv_renew();
	return true;
}

uint16_t
tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg)
{
	struct pbuf *p = (struct pbuf *)ref;
	(void)arg;
	uint16_t len = pbuf_copy_partial(p, dst, p->tot_len, 0);
	pbuf_free(p);
	return len;
}
