#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../leds/color.h"

// Host-side tests for the pure RGB hex helpers shared by the firmware and
// the web/script layer. Parse accepts "#RRGGBB", "RRGGBB", "off" and an empty
// string (off); format writes "" for black and "#RRGGBB" uppercase otherwise.

static int failures = 0;

static void expect(bool condition, const char* message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    failures++;
  }
}

static void expectRgb(uint8_t r, uint8_t g, uint8_t b, uint8_t wantR,
                      uint8_t wantG, uint8_t wantB, const char* message) {
  if (r != wantR || g != wantG || b != wantB) {
    printf("FAIL: %s (got %u,%u,%u, want %u,%u,%u)\n", message,
           (unsigned)r, (unsigned)g, (unsigned)b, (unsigned)wantR,
           (unsigned)wantG, (unsigned)wantB);
    failures++;
  }
}

static void testParseHashPrefix() {
  uint8_t r = 1, g = 2, b = 3;
  expect(rgbParseHex("#FF8000", r, g, b), "parse #RRGGBB uppercase");
  expectRgb(r, g, b, 0xFF, 0x80, 0x00, "#FF8000 value");
}

static void testParseWithoutHash() {
  uint8_t r = 0, g = 0, b = 0;
  expect(rgbParseHex("112233", r, g, b), "parse RRGGBB without hash");
  expectRgb(r, g, b, 0x11, 0x22, 0x33, "112233 value");
}

static void testParseCaseInsensitive() {
  uint8_t r = 0, g = 0, b = 0;
  expect(rgbParseHex("#aabbcc", r, g, b), "parse lowercase");
  expectRgb(r, g, b, 0xAA, 0xBB, 0xCC, "#aabbcc value");

  expect(rgbParseHex("AaBbCc", r, g, b), "parse mixed case");
  expectRgb(r, g, b, 0xAA, 0xBB, 0xCC, "AaBbCc value");

  expect(rgbParseHex("#000000", r, g, b), "parse explicit black");
  expectRgb(r, g, b, 0x00, 0x00, 0x00, "#000000 value");

  expect(rgbParseHex("#FFFFFF", r, g, b), "parse white");
  expectRgb(r, g, b, 0xFF, 0xFF, 0xFF, "#FFFFFF value");
}

static void testParseOff() {
  uint8_t r = 0xFF, g = 0xFF, b = 0xFF;
  expect(rgbParseHex("", r, g, b), "parse empty string");
  expectRgb(r, g, b, 0, 0, 0, "empty string clears channels");

  r = g = b = 0xFF;
  expect(rgbParseHex("off", r, g, b), "parse off");
  expectRgb(r, g, b, 0, 0, 0, "off clears channels");

  r = g = b = 0xFF;
  expect(rgbParseHex("OFF", r, g, b), "parse OFF");
  expectRgb(r, g, b, 0, 0, 0, "OFF clears channels");
}

static void testParseInvalid() {
  uint8_t r = 0, g = 0, b = 0;

  expect(!rgbParseHex(nullptr, r, g, b), "nullptr is rejected");

  // Wrong length: missing or extra digits, including with the hash prefix.
  expect(!rgbParseHex("12345", r, g, b), "5 digits rejected");
  expect(!rgbParseHex("1234567", r, g, b), "7 digits rejected");
  expect(!rgbParseHex("#12345", r, g, b), "# plus 5 digits rejected");
  expect(!rgbParseHex("#1234567", r, g, b), "# plus 7 digits rejected");
  expect(!rgbParseHex("#", r, g, b), "lone hash rejected");

  // Non-hex characters.
  expect(!rgbParseHex("GGGGGG", r, g, b), "non-hex letters rejected");
  expect(!rgbParseHex("#12G456", r, g, b), "non-hex inside color rejected");
  expect(!rgbParseHex("12345z", r, g, b), "lowercase non-hex rejected");
  expect(!rgbParseHex("123 45", r, g, b), "space inside color rejected");

  // Only exact "off" spellings are recognized as off, not arbitrary text.
  expect(!rgbParseHex("on", r, g, b), "on rejected");
  expect(!rgbParseHex("offf", r, g, b), "long off rejected");
}

static void testFormatHex() {
  char out[8];

  memset(out, 'X', sizeof(out));
  expect(rgbFormatHex(0xFF, 0x80, 0x0A, out, sizeof(out)), "format full color");
  expect(strcmp(out, "#FF800A") == 0, "format is #RRGGBB uppercase");

  expect(rgbFormatHex(0x12, 0x34, 0x56, out, sizeof(out)), "format mixed digits");
  expect(strcmp(out, "#123456") == 0, "format keeps leading zeroes");

  expect(rgbFormatHex(0xFF, 0xFF, 0xFF, out, sizeof(out)), "format white");
  expect(strcmp(out, "#FFFFFF") == 0, "format white value");
}

static void testFormatBlack() {
  char out[8];
  memset(out, 'X', sizeof(out));

  expect(rgbFormatHex(0, 0, 0, out, sizeof(out)), "format black succeeds");
  expect(out[0] == '\0', "format black writes empty string");

  // Black needs only one byte for the terminator.
  char one = 'X';
  expect(rgbFormatHex(0, 0, 0, &one, 1), "format black fits a 1-byte buffer");
  expect(one == '\0', "format black terminates a 1-byte buffer");
}

static void testFormatSmallBuffer() {
  // A full "#RRGGBB" needs 8 bytes (7 chars + NUL).
  char out[8];
  for (size_t size = 1; size < 8; size++) {
    memset(out, 'X', sizeof(out));
    expect(!rgbFormatHex(0x11, 0x22, 0x33, out, size),
           "buffer smaller than 8 bytes is rejected");
    expect(out[0] == 'X', "too-small buffer is left untouched");
  }

  memset(out, 'X', sizeof(out));
  expect(!rgbFormatHex(0x11, 0x22, 0x33, out, 0), "zero size is rejected");
  expect(!rgbFormatHex(0x11, 0x22, 0x33, nullptr, sizeof(out)),
         "null out pointer is rejected");
  expect(!rgbFormatHex(0, 0, 0, nullptr, sizeof(out)),
         "null out pointer is rejected for black");
  expect(!rgbFormatHex(0, 0, 0, out, 0), "zero size is rejected for black");
}

static void testRoundTrip() {
  static const uint8_t colors[][3] = {
      {0x00, 0x00, 0x00}, {0x01, 0x02, 0x03}, {0xFF, 0x00, 0x00},
      {0x00, 0xFF, 0x00}, {0x00, 0x00, 0xFF}, {0xAB, 0xCD, 0xEF},
      {0xFF, 0xFF, 0xFF},
  };

  char out[8];
  for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
    const uint8_t r = colors[i][0];
    const uint8_t g = colors[i][1];
    const uint8_t b = colors[i][2];
    expect(rgbFormatHex(r, g, b, out, sizeof(out)), "round-trip format");
    uint8_t pr = 1, pg = 2, pb = 3;
    expect(rgbParseHex(out, pr, pg, pb), "round-trip parse");
    expectRgb(pr, pg, pb, r, g, b, "round-trip value matches");
  }
}

int main() {
  testParseHashPrefix();
  testParseWithoutHash();
  testParseCaseInsensitive();
  testParseOff();
  testParseInvalid();
  testFormatHex();
  testFormatBlack();
  testFormatSmallBuffer();
  testRoundTrip();

  if (failures == 0) {
    printf("All leds color tests passed\n");
    return 0;
  }
  printf("%d leds color test(s) failed\n", failures);
  return 1;
}
