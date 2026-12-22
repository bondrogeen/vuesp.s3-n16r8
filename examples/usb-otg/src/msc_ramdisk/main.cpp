#include <Arduino.h>
#include "USB.h"
#include "USBMSC.h"

#if ARDUINO_USB_MODE
#error "This example requires ARDUINO_USB_MODE=0 (TinyUSB device mode). Check platformio.ini."
#endif

USBMSC MSC;

#define FAT_U8(v) ((v) & 0xFF)
#define FAT_U16(v) FAT_U8(v), FAT_U8((v) >> 8)
#define FAT_U32(v) FAT_U8(v), FAT_U8((v) >> 8), FAT_U8((v) >> 16), FAT_U8((v) >> 24)
#define FAT_MS2B(s, ms) FAT_U8(((((s) & 0x1) * 1000) + (ms)) / 10)
#define FAT_HMS2B(h, m, s) FAT_U8(((s) >> 1) | (((m) & 0x7) << 5)), FAT_U8((((m) >> 3) & 0x7) | ((h) << 3))
#define FAT_YMD2B(y, m, d) FAT_U8(((d) & 0x1F) | (((m) & 0x7) << 5)), FAT_U8((((m) >> 3) & 0x1) | ((((y) - 1980) & 0x7F) << 1))
#define FAT_TBL2B(l, h) FAT_U8(l), FAT_U8(((l >> 8) & 0xF) | ((h << 4) & 0xF0)), FAT_U8(h >> 4)

#define README_CONTENTS \
  "vuesp USB OTG MSC RAM disk demo.\r\n\r\n" \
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
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("usb-otg msc_ramdisk ready (32 KiB FAT12 in RAM)");

  USB.productName("vuesp USB MSC RAMDisk");
  USB.manufacturerName("vuesp");

  USB.onEvent(usbEventCallback);
  MSC.vendorID("vuesp");
  MSC.productID("RAMDISK");
  MSC.productRevision("1.0");
  MSC.onStartStop(onStartStop);
  MSC.onRead(onRead);
  MSC.onWrite(onWrite);

  bool mscOk = MSC.begin(DISK_SECTOR_COUNT, DISK_SECTOR_SIZE);
  Serial.printf("[MSC] begin=%d\n", (int)mscOk);

  USB.begin();
  MSC.mediaPresent(true);
  Serial.println("[MSC] mediaPresent=true (after USB.begin)");
}

void loop() {
  // Keep media_present=true after TinyUSB is initialized.
  static uint32_t lastMediaPresentMs = 0;
  uint32_t now = millis();
  if (now - lastMediaPresentMs >= 500) {
    lastMediaPresentMs = now;
    MSC.mediaPresent(true);
  }
}
