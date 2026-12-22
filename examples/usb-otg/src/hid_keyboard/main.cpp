#include <Arduino.h>
#include "USB.h"
#include "USBHID.h"
#include "USBHIDKeyboard.h"

#if ARDUINO_USB_MODE
#error "This example requires ARDUINO_USB_MODE=0 (TinyUSB device mode). Check platformio.ini."
#endif

USBHID HID;
USBHIDKeyboard Keyboard;

const int BUTTON_PIN = 0;  // BOOT на ESP32-S3, INPUT_PULLUP; не нажимать при старте
const char* TEST_TEXT = "hello from vuesp usb-otg\n";

static bool buttonJustPressed() {
  static int lastState = HIGH;
  static uint32_t lastChangeMs = 0;
  int state = digitalRead(BUTTON_PIN);
  if (state != lastState) {
    uint32_t now = millis();
    if (now - lastChangeMs < 30) {
      return false;
    }
    lastChangeMs = now;
    lastState = state;
    return state == LOW;
  }
  return false;
}

static void typeText(const char* text) {
  if (!HID.ready()) {
    Serial.println("[HID] not ready, host is not configured");
    return;
  }
  Serial.printf("[HID] typing: %s", text);
  while (*text) {
    if (!HID.ready()) {
      Keyboard.releaseAll();
      Serial.println("[HID] disconnected while typing");
      return;
    }
    Keyboard.write((uint8_t)*text++);
    delay(20);
  }
  Keyboard.releaseAll();
  Serial.println("[HID] done");
}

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
  } else if (event_base == ARDUINO_USB_HID_EVENTS) {
    arduino_usb_hid_event_data_t* data = (arduino_usb_hid_event_data_t*)event_data;
    switch (event_id) {
      case ARDUINO_USB_HID_SET_PROTOCOL_EVENT:
        Serial.printf("[HID] SET PROTOCOL: %s\n", data->set_protocol.protocol ? "REPORT" : "BOOT");
        break;
      case ARDUINO_USB_HID_SET_IDLE_EVENT:
        Serial.printf("[HID] SET IDLE: %u\n", data->set_idle.idle_rate);
        break;
      default:
        break;
    }
  } else if (event_base == ARDUINO_USB_HID_KEYBOARD_EVENTS) {
    arduino_usb_hid_keyboard_event_data_t* data = (arduino_usb_hid_keyboard_event_data_t*)event_data;
    switch (event_id) {
      case ARDUINO_USB_HID_KEYBOARD_LED_EVENT:
        Serial.printf("[HID] KEYBOARD LED: NumLock:%u, CapsLock:%u, ScrollLock:%u\n",
                      data->numlock, data->capslock, data->scrolllock);
        break;
      default:
        break;
    }
  }
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("usb-otg hid_keyboard ready");
  Serial.println("Press BOOT (GPIO0) or send 't' over UART to type a test string.");

  USB.productName("vuesp USB HID Keyboard");
  USB.manufacturerName("vuesp");

  USB.onEvent(usbEventCallback);
  HID.onEvent(usbEventCallback);
  Keyboard.onEvent(usbEventCallback);

  HID.begin();
  Keyboard.begin();
  USB.begin();
}

void loop() {
  if (buttonJustPressed()) {
    Serial.println("[BOOT] pressed");
    typeText(TEST_TEXT);
  }

  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c == 't' || c == 'T') {
      typeText(TEST_TEXT);
    }
  }
}
