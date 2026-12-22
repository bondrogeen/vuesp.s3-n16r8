#include <Arduino.h>
#include "USB.h"
#include "USBVendor.h"

#if ARDUINO_USB_MODE
#error "This example requires ARDUINO_USB_MODE=0 (TinyUSB device mode). Check platformio.ini."
#endif

USBVendor Vendor;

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
  } else if (event_base == ARDUINO_USB_VENDOR_EVENTS) {
    arduino_usb_vendor_event_data_t* data = (arduino_usb_vendor_event_data_t*)event_data;
    switch (event_id) {
      case ARDUINO_USB_VENDOR_DATA_EVENT: {
        uint8_t buf[64];
        size_t remaining = data->data.len;
        Serial.printf("[VENDOR] RX %u bytes:", (unsigned)data->data.len);
        while (remaining > 0) {
          size_t chunk = remaining < sizeof(buf) ? remaining : sizeof(buf);
          int len = Vendor.read(buf, chunk);
          if (len <= 0) {
            break;
          }
          Serial.write(buf, (size_t)len);
          Vendor.write(buf, (size_t)len);
          remaining -= (size_t)len;
        }
        Serial.println();
        break;
      }
      default:
        break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("usb-otg vendor_webusb ready");
  Serial.println("Type text in UART to send it to the Vendor bulk OUT endpoint.");
  Serial.println("Data received by the device is logged and echoed back over bulk IN.");

  USB.productName("vuesp USB Vendor");
  USB.manufacturerName("vuesp");
  USB.webUSB(true);
  USB.webUSBURL("https://vuesp.ru/");

  USB.onEvent(usbEventCallback);
  Vendor.onEvent(usbEventCallback);

  Vendor.begin();
  USB.begin();
}

void loop() {
  uint8_t buf[64];
  while (Serial.available() > 0) {
    size_t len = Serial.available();
    if (len > sizeof(buf)) {
      len = sizeof(buf);
    }
    len = Serial.read(buf, len);
    if (len == 0) {
      break;
    }
    if (Vendor.mounted()) {
      Vendor.write(buf, len);
    } else {
      Serial.println("[UART] Vendor interface is not mounted, data dropped");
    }
  }
}
