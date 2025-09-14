#include "utils.h"

void printHex(const uint8_t *const buf, size_t bufSize) {
  for (size_t i = 0; i < bufSize; i += 1) {
    printf("%02x ", buf[i]);
  }
  printf("\n");
  fflush(stdout);
}
