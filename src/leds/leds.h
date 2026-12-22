#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>

void ledsSetup();
void ledsApplyColor(const char* hex);
const char* ledsCurrentHex();

#endif
