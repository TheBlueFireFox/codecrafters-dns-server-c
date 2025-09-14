#ifndef PROCESSING_H
#define PROCESSING_H
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>

struct ForwardServerAddr {
  int udpServer;
  struct addrinfo *serverAddr;
};

typedef struct ForwardServerAddr ForwardServerAddr;

size_t processing(const uint8_t *bufIn, size_t bufInSize, uint8_t *bufOut,
                  size_t bufOutSize, ForwardServerAddr *fsa);

#endif
