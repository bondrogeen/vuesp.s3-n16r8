#include <Arduino.h>
#include "USB.h"
#include "USBHID.h"
#include "USBHIDMouse.h"

#if ARDUINO_USB_MODE
#error "This example requires ARDUINO_USB_MODE=0 (TinyUSB device mode). Check platformio.ini."
#endif

USBHID HID;
USBHIDMouse Mouse;

const int BUTTON_PIN = 0;  // BOOT на ESP32-S3, INPUT_PULLUP; не нажимать при старте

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

static bool moveStep(int8_t dx, int8_t dy) {
  if (!HID.ready()) {
    return false;
  }
  Mouse.move(dx, dy, 0, 0);
  delay(15);
  return true;
}

static void drawSquareAndClick() {
  if (!HID.ready()) {
    Serial.println("[HID] not ready, host is not configured");
    return;
  }

  Serial.println("[HID] moving cursor in a square");
  const int8_t step = 10;
  const int stepsPerSide = 4;

  for (int i = 0; i < stepsPerSide; i++) {
    if (!moveStep(step, 0)) {
      Serial.println("[HID] disconnected");
      return;
    }
  }
  for (int i = 0; i < stepsPerSide; i++) {
    if (!moveStep(0, step)) {
      Serial.println("[HID] disconnected");
      return;
    }
  }
  for (int i = 0; i < stepsPerSide; i++) {
    if (!moveStep(-step, 0)) {
      Serial.println("[HID] disconnected");
      return;
    }
  }
  for (int i = 0; i < stepsPerSide; i++) {
    if (!moveStep(0, -step)) {
      Serial.println("[HID] disconnected");
      return;
    }
  }

  if (!HID.ready()) {
    Serial.println("[HID] disconnected before click");
    return;
  }
  Mouse.click(MOUSE_LEFT);
  Serial.println("[HID] left click sent");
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
  }
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("usb-otg hid_mouse ready");
  Serial.println("Press BOOT (GPIO0) or send 't' over UART to move in a square and click.");

  USB.productName("vuesp USB HID Mouse");
  USB.manufacturerName("vuesp");

  USB.onEvent(usbEventCallback);
  HID.onEvent(usbEventCallback);

  HID.begin();
  Mouse.begin();
  USB.begin();
}

void loop() {
  if (buttonJustPressed()) {
    Serial.println("[BOOT] pressed");
    drawSquareAndClick();
  }

  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c == 't' || c == 'T' || c == 'm' || c == 'M') {
      drawSquareAndClick();
    }
  }
}
