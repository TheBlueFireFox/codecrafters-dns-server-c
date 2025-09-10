#include <errno.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "message.h"
#include "processing.h"

static void printHex(const uint8_t *const buf, size_t bufSize) {
  for (size_t i = 0; i < bufSize; i += 1) {
    printf("%02x ", buf[i]);
  }
  printf("\n");
}

int main() {
  // Disable output buffering
  setbuf(stdout, NULL);
  setbuf(stderr, NULL);

  // You can use print statements as follows for debugging, they'll be visible
  // when running tests.
  printf("Logs from your program will appear here!\n");

  // Uncomment this block to pass the first stage
  int udpSocket;
  struct sockaddr_in clientAddress;

  udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
  if (udpSocket == -1) {
    printf("Socket creation failed: %s...\n", strerror(errno));
    return 1;
  }

  // Since the tester restarts your program quite often, setting REUSE_PORT
  // ensures that we don't run into 'Address already in use' errors
  int reuse = 1;
  if (setsockopt(udpSocket, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) <
      0) {
    printf("SO_REUSEPORT failed: %s \n", strerror(errno));
    return 1;
  }

  struct sockaddr_in serv_addr = {
      .sin_family = AF_INET,
      .sin_port = htons(2053),
      .sin_addr = {htonl(INADDR_ANY)},
  };

  if (bind(udpSocket, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0) {
    printf("Bind failed: %s \n", strerror(errno));
    return 1;
  }

  int bytesRead;
  uint8_t bufferIn[MESSAGE_SIZE + 1];
  uint8_t bufferOut[MESSAGE_SIZE + 1];
  socklen_t clientAddrLen = sizeof(clientAddress);

  while (1) {
    memset(bufferIn, 0, MESSAGE_SIZE);
    memset(bufferOut, 0, MESSAGE_SIZE);

    // Receive data
    bytesRead = recvfrom(udpSocket, bufferIn, MESSAGE_SIZE, 0,
                         (struct sockaddr *)&clientAddress, &clientAddrLen);
    if (bytesRead == -1) {
      perror("Error receiving data");
      break;
    }

    bufferIn[bytesRead] = '\0';

    printf("Received %d bytes:\n", bytesRead);
    printHex(bufferIn, bytesRead);

    // TODO: parse & process
    size_t responseSize =
        processing(bufferIn, bytesRead, bufferOut, MESSAGE_SIZE);

    printf("Produced %zu bytes:\n", responseSize);
    printHex(bufferOut, responseSize);

    // Send response
    if (sendto(udpSocket, bufferOut, responseSize, 0,
               (struct sockaddr *)&clientAddress,
               sizeof(clientAddress)) == -1) {
      perror("Failed to send response");
    }
  }

  close(udpSocket);

  return 0;
}
