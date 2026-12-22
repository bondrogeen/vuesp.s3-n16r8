#ifndef VUESP_USB_UART_BRIDGE_H
#define VUESP_USB_UART_BRIDGE_H

#include <stdint.h>

class USBCDC;

static const uint8_t kUsbUartBridgeTxPin = 17;
static const uint8_t kUsbUartBridgeRxPin = 18;
static const uint8_t kUsbUartBridgeEnPin = 4;
static const uint8_t kUsbUartBridgeBootPin = 5;

bool usbUartBridgeBegin(USBCDC* cdc);
void usbUartBridgeLoop();

#endif
