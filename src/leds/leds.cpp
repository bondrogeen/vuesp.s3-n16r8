#include "./leds.h"

#include <Arduino.h>
#include <driver/rmt.h>
#include <string.h>

#include "./color.h"
#include "../const/features.h"
#include "../device/device.h"
#include "../utils/log.h"
#if VUESP_SCRIPT
#include "../runner/bytecode/BytecodeService.h"
#endif

#ifndef VUESP_RGB_GPIO
#define VUESP_RGB_GPIO 48
#endif

// WS2812B timing at 40 MHz (clk_div = 2 on the 80 MHz APB clock, 25 ns tick):
// T0H 16, T0L 32, T1H 32, T1L 16; reset >= 50 us (2400 ticks = 60 us).
static const uint8_t kLedPin = VUESP_RGB_GPIO;
static const uint8_t kLedCount = 1;
static const uint8_t kClkDiv = 2;
static const uint16_t kT0H = 16;
static const uint16_t kT0L = 32;
static const uint16_t kT1H = 32;
static const uint16_t kT1L = 16;
static const uint16_t kResetTicks = 2400;

static rmt_channel_t kLedChannel = RMT_CHANNEL_0;
static bool ledReady = false;
static char currentHex[8] = "";

static void syncDeviceField() {
  memset(device.rgb, 0, sizeof(device.rgb));
  strncpy(device.rgb, currentHex, sizeof(device.rgb) - 1);
}

static bool initLed(rmt_channel_t channel, uint8_t gpio) {
  rmt_config_t config = {};
  config.rmt_mode = RMT_MODE_TX;
  config.channel = channel;
  config.gpio_num = (gpio_num_t)gpio;
  config.clk_div = kClkDiv;
  config.mem_block_num = 2;
  config.flags = 0;
  config.tx_config.carrier_freq_hz = 38000;
  config.tx_config.carrier_level = RMT_CARRIER_LEVEL_HIGH;
  config.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
  config.tx_config.carrier_duty_percent = 33;
#if SOC_RMT_SUPPORT_TX_LOOP_COUNT
  config.tx_config.loop_count = 0;
#endif
  config.tx_config.carrier_en = false;
  config.tx_config.loop_en = false;
  config.tx_config.idle_output_en = true;

  esp_err_t err = rmt_config(&config);
  if (err != ESP_OK) {
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[leds] rmt_config gpio %u: %d\n", (unsigned)gpio, (int)err);
#endif
    return false;
  }

  err = rmt_driver_install(channel, 0, 0);
  if (err != ESP_OK) {
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[leds] rmt_driver_install ch %u: %d\n", (unsigned)channel, (int)err);
#endif
    return false;
  }

  return true;
}

static void sendLed(uint8_t r, uint8_t g, uint8_t b) {
  if (!ledReady) return;

  rmt_item32_t items[3 * 24 + 1];
  uint16_t count = 0;
  // Typical WS2812B order is GRB. If colors look swapped on a specific board,
  // swap r/g here (or verify the LED datasheet/module order).
  const uint8_t bytes[3] = {g, r, b};

  for (uint8_t led = 0; led < kLedCount; led++) {
    for (uint8_t byte = 0; byte < 3; byte++) {
      const uint8_t value = bytes[byte];
      for (int8_t bit = 7; bit >= 0; bit--) {
        const bool one = (value >> bit) & 1;
        items[count].duration0 = one ? kT1H : kT0H;
        items[count].level0 = 1;
        items[count].duration1 = one ? kT1L : kT0L;
        items[count].level1 = 0;
        count++;
      }
    }
  }

  // Reset low time after the last bit.
  items[count].duration0 = kResetTicks;
  items[count].level0 = 0;
  items[count].duration1 = 0;
  items[count].level1 = 0;
  count++;

  const esp_err_t err = rmt_write_items(kLedChannel, items, count, true);
  if (err != ESP_OK) {
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[leds] rmt_write_items ch %u: %d\n", (unsigned)kLedChannel, (int)err);
#endif
  }
}

static void applyRgb(uint8_t r, uint8_t g, uint8_t b) {
  char formatted[8];
  if (!rgbFormatHex(r, g, b, formatted, sizeof(formatted))) return;
  strncpy(currentHex, formatted, sizeof(currentHex) - 1);
  currentHex[sizeof(currentHex) - 1] = '\0';
  sendLed(r, g, b);
  syncDeviceField();
}

#if VUESP_SCRIPT
static bool valueToInt(const Value& value, int32_t& out) {
  if (value.type == VAL_INT) {
    out = value.intVal;
    return true;
  }
  if (value.type == VAL_UINT) {
    out = (int32_t)value.uintVal;
    return true;
  }
  if (value.type == VAL_FLOAT) {
    out = (int32_t)value.floatVal;
    return true;
  }
  return false;
}

static bool rgbHandler(uint8_t paramCount, const Value* params, Value& result, void*) {
  if (!params) return false;

  if (paramCount == 1) {
    if (params[0].type != VAL_STRING) return false;
    char hex[16];
    uint8_t len = params[0].stringVal.len;
    if (len > sizeof(hex) - 1) len = sizeof(hex) - 1;
    memcpy(hex, params[0].stringVal.data, len);
    hex[len] = '\0';
    // An empty color or "off" turns the LED off.
    ledsApplyColor(hex);
  } else if (paramCount == 3) {
    int32_t values[3];
    for (uint8_t i = 0; i < 3; i++) {
      if (!valueToInt(params[i], values[i])) return false;
      if (values[i] < 0) values[i] = 0;
      if (values[i] > 255) values[i] = 255;
    }
    char formatted[8];
    if (!rgbFormatHex((uint8_t)values[0], (uint8_t)values[1], (uint8_t)values[2],
                      formatted, sizeof(formatted))) {
      return false;
    }
    ledsApplyColor(formatted);
  } else {
    return false;
  }

  result.type = VAL_INT;
  result.intVal = 1;
  return true;
}
#endif

void ledsSetup() {
  ledReady = initLed(kLedChannel, kLedPin);

  // Start dark; the saved color is applied right after setup by the caller.
  sendLed(0, 0, 0);

#if VUESP_SCRIPT
  bytecodeService.vm().registerFunction(6, rgbHandler);
#endif
}

void ledsApplyColor(const char* hex) {
  char local[8] = "";
  if (hex) {
    strncpy(local, hex, sizeof(local) - 1);
    local[sizeof(local) - 1] = '\0';
  }

  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  if (!rgbParseHex(local, r, g, b)) {
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[leds] invalid color: %s\n", local);
#endif
    r = 0;
    g = 0;
    b = 0;
  }

  applyRgb(r, g, b);
}

const char* ledsCurrentHex() {
  return currentHex;
}
