#include "server.h"

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"
#include "message.h"
#include "processing.h"

int setupSocket(int *udpSocket) {
  *udpSocket = socket(AF_INET, SOCK_DGRAM, 0);

  if (*udpSocket == -1) {
    printf("Socket creation failed: %s...\n", strerror(errno));
    return 1;
  }

  // Since the tester restarts your program quite often, setting REUSE_PORT
  // ensures that we don't run into 'Address already in use' errors
  int reuse = 1;
  if (setsockopt(*udpSocket, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) <
      0) {
    printf("SO_REUSEPORT failed: %s \n", strerror(errno));
    return 1;
  }

  return 0;
}

int setupServerUdpSocket(int *udpSocket) {
  if (setupSocket(udpSocket) != 0) {
    return 1;
  }

  struct sockaddr_in serv_addr = {
      .sin_family = AF_INET,
      .sin_port = htons(2053),
      .sin_addr = {htonl(INADDR_ANY)},
  };

  if (bind(*udpSocket, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0) {
    printf("Bind failed: %s \n", strerror(errno));
    return 1;
  }
  return 0;
}

int setupForwardUdpSocket(ServerArgs *args, ForwardServerAddr *fsa) {
  if (setupSocket(&fsa->udpServer) != 0) {
    return 1;
  }

  int rv;
  struct addrinfo hints;
  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_DGRAM;

  if ((rv = getaddrinfo(args->ip, args->port, &hints, &fsa->serverAddr)) != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
    return 1;
  }

  return 0;
}

int server(ServerArgs *args) {

  // Uncomment this block to pass the first stage
  ForwardServerAddr fsa;
  int udpSocket;
  struct sockaddr_in clientAddress;

  if (setupServerUdpSocket(&udpSocket) != 0) {
    return 1;
  }

  if (setupForwardUdpSocket(args, &fsa) != 0) {
    return 1;
  }

  int bytesRead;
  uint8_t bufferIn[MESSAGE_SIZE + 1];
  uint8_t bufferOut[MESSAGE_SIZE + 1];
  socklen_t clientAddrLen = sizeof(clientAddress);

  while (1) {
    memset(bufferIn, 0, MESSAGE_SIZE + 1);
    memset(bufferOut, 0, MESSAGE_SIZE + 1);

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

    size_t responseSize =
        processing(bufferIn, bytesRead, bufferOut, MESSAGE_SIZE, &fsa);

    printf("Produced %zu bytes:\n", responseSize);
    printHex(bufferOut, responseSize);

    // Send response
    if (sendto(udpSocket, bufferOut, responseSize, 0,
               (struct sockaddr *)&clientAddress,
               sizeof(clientAddress)) == -1) {
      perror("Failed to send response");
    }
  }

  close(fsa.udpServer);
  close(udpSocket);
  freeaddrinfo(fsa.serverAddr);
  return 0;
}
