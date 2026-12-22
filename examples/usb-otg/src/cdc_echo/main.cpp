#include <Arduino.h>
#include "USB.h"

#if ARDUINO_USB_MODE
#error "This example requires ARDUINO_USB_MODE=0 (TinyUSB device mode). Check platformio.ini."
#endif

USBCDC USBSerial;

static void usbEventCallback(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
  if (event_base == ARDUINO_USB_EVENTS) {
    arduino_usb_event_data_t* data = (arduino_usb_event_data_t*)event_data;
    switch (event_id) {
      case ARDUINO_USB_STARTED_EVENT:
        Serial.println("[USB] PLUGGED");
        break;
      case ARDUINO_USB_STOPPED_EVENT:
        Serial.println("[USB] UNPLUGGED");
        break;
      case ARDUINO_USB_SUSPEND_EVENT:
        Serial.printf("[USB] SUSPENDED: remote_wakeup_en: %u\n", data->suspend.remote_wakeup_en);
        break;
      case ARDUINO_USB_RESUME_EVENT:
        Serial.println("[USB] RESUMED");
        break;
      default:
        break;
    }
  } else if (event_base == ARDUINO_USB_CDC_EVENTS) {
    arduino_usb_cdc_event_data_t* data = (arduino_usb_cdc_event_data_t*)event_data;
    switch (event_id) {
      case ARDUINO_USB_CDC_CONNECTED_EVENT:
        Serial.println("[CDC] CONNECTED");
        break;
      case ARDUINO_USB_CDC_DISCONNECTED_EVENT:
        Serial.println("[CDC] DISCONNECTED");
        break;
      case ARDUINO_USB_CDC_LINE_STATE_EVENT:
        Serial.printf("[CDC] LINE STATE: dtr: %u, rts: %u\n", data->line_state.dtr, data->line_state.rts);
        break;
      case ARDUINO_USB_CDC_LINE_CODING_EVENT:
        Serial.printf("[CDC] LINE CODING: bit_rate: %u, data_bits: %u, stop_bits: %u, parity: %u\n",
                      data->line_coding.bit_rate, data->line_coding.data_bits,
                      data->line_coding.stop_bits, data->line_coding.parity);
        break;
      case ARDUINO_USB_CDC_RX_EVENT: {
        uint8_t buf[64];
        size_t remaining = data->rx.len;
        Serial.printf("[CDC] RX %u bytes\n", (unsigned)data->rx.len);
        while (remaining > 0) {
          size_t chunk = remaining < sizeof(buf) ? remaining : sizeof(buf);
          size_t len = USBSerial.read(buf, chunk);
          if (len == 0) {
            break;
          }
          USBSerial.write(buf, len);
          remaining -= len;
        }
        break;
      }
      case ARDUINO_USB_CDC_RX_OVERFLOW_EVENT:
        Serial.printf("[CDC] RX overflow, dropped: %u bytes\n", (unsigned)data->rx_overflow.dropped_bytes);
        break;
      default:
        break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("usb-otg cdc_echo ready");

  USB.productName("vuesp USB CDC");
  USB.manufacturerName("vuesp");

  USB.onEvent(usbEventCallback);
  USBSerial.onEvent(usbEventCallback);

  USBSerial.begin();
  USB.begin();
}

void loop() {
  // UART (USB-UART bridge) -> USB CDC
  uint8_t buf[64];
  while (Serial.available() > 0) {
    size_t len = Serial.available();
    if (len > sizeof(buf)) {
      len = sizeof(buf);
    }
    len = Serial.read(buf, len);
    if (len > 0) {
      USBSerial.write(buf, len);
    }
  }
}
