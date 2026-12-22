#ifndef VUESP_FEATURES_H
#define VUESP_FEATURES_H

#include "../generated/vuespConfig.h"

// Feature flags come from vuesp.config.yaml through the generated header.
// A build flag such as -DVUESP_MODBUS=1 can still override the generated value.
//
// Sources of disabled features remain in the repository; the feature is either
// excluded from the build or guarded by #if VUESP_*.

#if VUESP_ETHERNET
#error "VUESP_ETHERNET is not supported on ESP32-S3."
#endif

#if VUESP_USB
#if (defined(ESP32) || defined(ESP8266)) && !defined(ARDUINO_ESP32S3_DEV)
#error "VUESP_USB is supported only on ESP32-S3."
#endif
#if defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE != 0
#error "VUESP_USB requires ARDUINO_USB_MODE=0 (TinyUSB device mode)."
#endif
#endif

#endif
