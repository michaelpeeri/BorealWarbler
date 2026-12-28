#include <string.h>

#include "tusb.h"
#include "class/net/net_device.h"

#define USB_VID 0xCAFE
#define USB_PID 0x4001

enum {
	STRID_LANGID = 0,
	STRID_MANUFACTURER,
	STRID_PRODUCT,
	STRID_SERIAL,
	STRID_INTERFACE,
	STRID_MAC,
	STRID_COUNT
};

enum {
	ITF_NUM_CDC = 0,
	ITF_NUM_TOTAL = 2
};

enum {
	EPNUM_NET_NOTIF = 0x81,
	EPNUM_NET_OUT   = 0x02,
	EPNUM_NET_IN    = 0x82,
};

#define NCM_CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_NCM_DESC_LEN)

extern "C" {
uint8_t tusb_get_device_serial(uint16_t *serial_str);
}

static tusb_desc_device_t const desc_device = {
	.bLength            = sizeof(tusb_desc_device_t),
	.bDescriptorType    = TUSB_DESC_DEVICE,
	.bcdUSB             = 0x0201,
	.bDeviceClass       = TUSB_CLASS_MISC,
	.bDeviceSubClass    = MISC_SUBCLASS_COMMON,
	.bDeviceProtocol    = MISC_PROTOCOL_IAD,
	.bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
	.idVendor           = USB_VID,
	.idProduct          = USB_PID,
	.bcdDevice          = 0x0100,
	.iManufacturer      = STRID_MANUFACTURER,
	.iProduct           = STRID_PRODUCT,
	.iSerialNumber      = STRID_SERIAL,
	.bNumConfigurations = 0x01
};

static uint8_t const desc_configuration[] = {
	TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, NCM_CONFIG_TOTAL_LEN, 0, 100),
	TUD_CDC_NCM_DESCRIPTOR(ITF_NUM_CDC, STRID_INTERFACE, STRID_MAC,
		EPNUM_NET_NOTIF, 64, EPNUM_NET_OUT, EPNUM_NET_IN,
		64, CFG_TUD_NET_MTU, 50,
		(uint8_t)((uint8_t)NCM_NETWORK_CAPS_ETH_FILTER | (uint8_t)NCM_NETWORK_CAPS_NTB_INPUT_SIZE)),
};

static char const* string_desc_arr[STRID_COUNT] = {
	[STRID_LANGID]       = (const char[]){0x09, 0x04},
	[STRID_MANUFACTURER] = "modm",
	[STRID_PRODUCT]      = "modm-test NCM",
	[STRID_SERIAL]       = NULL,
	[STRID_INTERFACE]    = "modm-test NCM interface",
	[STRID_MAC]          = NULL,
};

uint8_t const*
tud_descriptor_device_cb(void)
{
	return (uint8_t const*)&desc_device;
}

uint8_t const*
tud_descriptor_configuration_cb(uint8_t index)
{
	(void)index;
	return desc_configuration;
}

uint16_t const*
tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
	(void)langid;
	static uint16_t desc_str[32 + 1];
	unsigned int chr_count = 0;

	switch (index) {
	case STRID_LANGID:
		memcpy(&desc_str[1], string_desc_arr[0], 2);
		chr_count = 1;
		break;

	case STRID_SERIAL:
		chr_count = tusb_get_device_serial(desc_str + 1);
		break;

	case STRID_MAC:
		for (unsigned i = 0; i < sizeof(tud_network_mac_address); i++) {
			desc_str[1 + chr_count++] = "0123456789ABCDEF"[(tud_network_mac_address[i] >> 4) & 0xf];
			desc_str[1 + chr_count++] = "0123456789ABCDEF"[(tud_network_mac_address[i] >> 0) & 0xf];
		}
		break;

	default: {
		if (index >= STRID_COUNT) {
			return NULL;
		}
		const char* str = string_desc_arr[index];
		chr_count = strlen(str);
		const size_t max_count = sizeof(desc_str) / sizeof(desc_str[0]) - 1;
		if (chr_count > max_count) {
			chr_count = max_count;
		}
		for (size_t i = 0; i < chr_count; i++) {
			desc_str[1 + i] = str[i];
		}
		break;
	}
	}

	desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * chr_count + 2));
	return desc_str;
}
