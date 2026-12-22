#include <Arduino.h>
#include "USB.h"
#include "USBHID.h"
#include "USBHIDKeyboard.h"
#include "USBMSC.h"

#if ARDUINO_USB_MODE
#error "This example requires ARDUINO_USB_MODE=0 (TinyUSB device mode). Check platformio.ini."
#endif

USBCDC USBSerial;
USBHID HID;
USBHIDKeyboard Keyboard;
USBMSC MSC;

const int BUTTON_PIN = 0;  // BOOT на ESP32-S3, INPUT_PULLUP; не нажимать при старте
const char* TEST_TEXT = "hello from vuesp composite\n";

#define FAT_U8(v) ((v) & 0xFF)
#define FAT_U16(v) FAT_U8(v), FAT_U8((v) >> 8)
#define FAT_U32(v) FAT_U8(v), FAT_U8((v) >> 8), FAT_U8((v) >> 16), FAT_U8((v) >> 24)
#define FAT_MS2B(s, ms) FAT_U8(((((s) & 0x1) * 1000) + (ms)) / 10)
#define FAT_HMS2B(h, m, s) FAT_U8(((s) >> 1) | (((m) & 0x7) << 5)), FAT_U8((((m) >> 3) & 0x7) | ((h) << 3))
#define FAT_YMD2B(y, m, d) FAT_U8(((d) & 0x1F) | (((m) & 0x7) << 5)), FAT_U8((((m) >> 3) & 0x1) | ((((y) - 1980) & 0x7F) << 1))
#define FAT_TBL2B(l, h) FAT_U8(l), FAT_U8(((l >> 8) & 0xF) | ((h << 4) & 0xF0)), FAT_U8(h >> 4)

#define README_CONTENTS \
  "vuesp USB OTG composite MSC RAM disk demo.\r\n\r\n" \
  "This volume is stored in ESP32-S3 RAM.\r\n" \
  "Changes are lost after power cycle or replug.\r\n"

static_assert(sizeof(README_CONTENTS) <= 512, "README does not fit into one cluster");

static const uint32_t DISK_SECTOR_COUNT = 64;  // 64 * 512 = 32 KiB
static const uint16_t DISK_SECTOR_SIZE = 512;
static const uint16_t DISC_SECTORS_PER_TABLE = 1;

static uint8_t msc_disk[DISK_SECTOR_COUNT][DISK_SECTOR_SIZE] = {
  // Block 0: Boot Sector (FAT12)
  {
    0xEB, 0x3C, 0x90,  // jump instruction
    'M', 'S', 'D', 'O', 'S', '5', '.', '0',  // OEM name
    FAT_U16(DISK_SECTOR_SIZE),        // bytes per sector
    FAT_U8(1),                        // sectors per cluster
    FAT_U16(1),                       // reserved sectors count
    FAT_U8(1),                        // file allocation tables number
    FAT_U16(16),                      // max root dir entries
    FAT_U16(DISK_SECTOR_COUNT),       // total sectors 16-bit
    0xF8,                             // media descriptor
    FAT_U16(DISC_SECTORS_PER_TABLE),  // sectors per allocation table
    FAT_U16(1),                       // sectors per track
    FAT_U16(1),                       // number of heads
    FAT_U32(0),                       // hidden sectors count
    FAT_U32(0),                       // total sectors 32-bit
    0x00,                             // physical drive number
    0x00,                             // reserved
    0x29,                             // extended boot signature
    FAT_U32(0x1234),                  // serial number
    'V', 'U', 'E', 'S', 'P', ' ', 'M', 'S', 'C', ' ', ' ',  // volume label (11 chars)
    'F', 'A', 'T', '1', '2', ' ', ' ', ' ',                  // file system type (8 chars)

    // Zero padding up to boot signature (448 bytes)
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    // boot signature
    0x55, 0xAA
  },

  // Block 1: FAT12 table
  {
    FAT_TBL2B(0xFF8, 0xFFF), FAT_TBL2B(0xFFF, 0x000)
  },

  // Block 2: Root directory
  {
    // volume label entry
    'V', 'U', 'E', 'S', 'P', ' ', 'M', 'S', 'C', ' ', ' ',
    0x08,  // FILE_ATTR_VOLUME_LABEL
    0x00,
    FAT_MS2B(0, 0),
    FAT_HMS2B(0, 0, 0),
    FAT_YMD2B(0, 0, 0),
    FAT_YMD2B(0, 0, 0),
    FAT_U16(0),
    FAT_HMS2B(13, 42, 30),
    FAT_YMD2B(2018, 11, 5),
    FAT_U16(0),
    FAT_U32(0),

    // README.TXT entry
    'R', 'E', 'A', 'D', 'M', 'E', ' ', ' ',
    'T', 'X', 'T',
    0x20,  // FILE_ATTR_ARCHIVE
    0x00,
    FAT_MS2B(1, 980),
    FAT_HMS2B(13, 42, 36),
    FAT_YMD2B(2018, 11, 5),
    FAT_YMD2B(2020, 11, 5),
    FAT_U16(0),
    FAT_HMS2B(13, 44, 16),
    FAT_YMD2B(2019, 11, 5),
    FAT_U16(2),  // start cluster
    FAT_U32(sizeof(README_CONTENTS) - 1)
  },

  // Block 3: README.TXT content (cluster 2)
  README_CONTENTS
};

static bool isDiskRangeValid(uint32_t lba, uint32_t offset, uint32_t bufsize) {
  if (lba >= DISK_SECTOR_COUNT || offset >= DISK_SECTOR_SIZE) {
    return false;
  }
  uint64_t start = (uint64_t)lba * DISK_SECTOR_SIZE + offset;
  uint64_t end = start + bufsize;
  return end <= (uint64_t)DISK_SECTOR_COUNT * DISK_SECTOR_SIZE;
}

// TinyUSB passes up to CFG_TUD_MSC_EP_BUFSIZE (4096 in core 2.0.17), so a
// single callback may cover several consecutive sectors.
static int32_t onWrite(uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t bufsize) {
  if (!isDiskRangeValid(lba, offset, bufsize)) {
    Serial.printf("[MSC] WRITE invalid: lba=%u offset=%u size=%u\n", lba, offset, bufsize);
    return -1;
  }
  Serial.printf("[MSC] WRITE lba=%u offset=%u size=%u\n", lba, offset, bufsize);
  uint32_t curLba = lba;
  uint32_t curOffset = offset;
  uint32_t remaining = bufsize;
  const uint8_t* src = buffer;
  while (remaining > 0) {
    uint32_t chunk = DISK_SECTOR_SIZE - curOffset;
    if (chunk > remaining) {
      chunk = remaining;
    }
    memcpy(msc_disk[curLba] + curOffset, src, chunk);
    src += chunk;
    remaining -= chunk;
    curLba++;
    curOffset = 0;
  }
  return (int32_t)bufsize;
}

static int32_t onRead(uint32_t lba, uint32_t offset, void* buffer, uint32_t bufsize) {
  if (!isDiskRangeValid(lba, offset, bufsize)) {
    Serial.printf("[MSC] READ invalid: lba=%u offset=%u size=%u\n", lba, offset, bufsize);
    return -1;
  }
  Serial.printf("[MSC] READ lba=%u offset=%u size=%u\n", lba, offset, bufsize);
  uint32_t curLba = lba;
  uint32_t curOffset = offset;
  uint32_t remaining = bufsize;
  uint8_t* dst = (uint8_t*)buffer;
  while (remaining > 0) {
    uint32_t chunk = DISK_SECTOR_SIZE - curOffset;
    if (chunk > remaining) {
      chunk = remaining;
    }
    memcpy(dst, msc_disk[curLba] + curOffset, chunk);
    dst += chunk;
    remaining -= chunk;
    curLba++;
    curOffset = 0;
  }
  return (int32_t)bufsize;
}

static bool onStartStop(uint8_t power_condition, bool start, bool load_eject) {
  Serial.printf("[MSC] START/STOP: power=%u start=%u eject=%u\n", power_condition, start, load_eject);
  return true;
}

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
  Serial.println("usb-otg composite_cdc_hid_msc ready");
  Serial.println("UART 't' or BOOT (GPIO0): type test string from HID keyboard.");
  Serial.println("USB CDC: echo. USB MSC: 32 KiB FAT12 RAM disk.");

  USB.productName("vuesp USB Composite");
  USB.manufacturerName("vuesp");

  USB.onEvent(usbEventCallback);
  USBSerial.onEvent(usbEventCallback);
  HID.onEvent(usbEventCallback);
  Keyboard.onEvent(usbEventCallback);

  MSC.vendorID("vuesp");
  MSC.productID("Composite");
  MSC.productRevision("1.0");
  MSC.onStartStop(onStartStop);
  MSC.onRead(onRead);
  MSC.onWrite(onWrite);

  // All interface begin() calls must happen before USB.begin().
  USBSerial.begin();
  HID.begin();
  Keyboard.begin();
  bool mscOk = MSC.begin(DISK_SECTOR_COUNT, DISK_SECTOR_SIZE);
  Serial.printf("[MSC] begin=%d\n", (int)mscOk);

  USB.begin();
  MSC.mediaPresent(true);
  Serial.println("[MSC] mediaPresent=true (after USB.begin)");
}

void loop() {
  // Keep media_present=true after TinyUSB is initialized.
  static uint32_t lastMediaPresentMs = 0;
  {
    uint32_t now = millis();
    if (now - lastMediaPresentMs >= 500) {
      lastMediaPresentMs = now;
      MSC.mediaPresent(true);
    }
  }

  // UART (USB-UART bridge) -> USB CDC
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
    for (size_t i = 0; i < len; i++) {
      if (buf[i] == 't' || buf[i] == 'T') {
        typeText(TEST_TEXT);
      }
    }
  }

  if (buttonJustPressed()) {
    Serial.println("[BOOT] pressed");
    typeText(TEST_TEXT);
  }
}
