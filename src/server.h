#ifndef SERVER_H
#define SERVER_H

#include <stdint.h>

struct ServerArgs {
  char* ip;
  char* port;
};

typedef struct ServerArgs ServerArgs;

int server(ServerArgs *args);

#endif
