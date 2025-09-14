#ifndef UTILS_H
#define UTILS_H
#include <stdint.h>
#include <stdio.h>

#ifdef NDEBUG
#define ASSERT(x)                                                              \
  do {                                                                         \
    (void)sizeof(x);                                                           \
  } while (0)
#else
#include <assert.h>
#define ASSERT(x) assert(x)
#endif

void printHex(const uint8_t *const buf, size_t bufSize);

#endif
