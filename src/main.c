#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "server.h"

void parseArgs(ServerArgs *args, int argc, char *argv[]) {
  int opt;
  int option_index = 0;

  static struct option long_options[] = {
      {"resolver", required_argument, 0, 'r'},
      {"help", no_argument, 0, 'h'},
      {0, 0, 0, 0}};

  while ((opt = getopt_long(argc, argv, "r:h", long_options, &option_index)) !=
         -1) {
    switch (opt) {
    case 'r': {
      char *arg = optarg;
      char *colon = strchr(arg, ':');
      if (!colon) {
        fprintf(stderr, "Error: resolver must be in the form <ip>:<port>\n");
        exit(EXIT_FAILURE);
      }

      *colon = '\0'; // split at ':'
      args->ip = arg;
      int port = atoi(colon + 1);

      if (port <= 0 || port > 65535) {
        fprintf(stderr, "Error: invalid port number: %d\n", port);
        exit(EXIT_FAILURE);
      }
      args->port = colon + 1;
      break;
    }
    case 'h':
      printf("Usage: %s --resolver <ip:port>\n", argv[0]);
      exit(EXIT_SUCCESS);
    default:
      fprintf(stderr, "Try '%s --help'\n", argv[0]);
      exit(EXIT_FAILURE);
    }
  }
}

int main(int argc, char *argv[]) {
  // Disable output buffering
  setbuf(stdout, NULL);
  setbuf(stderr, NULL);

  // You can use print statements as follows for debugging, they'll be visible
  // when running tests.
  printf("Logs from your program will appear here!\n");

  ServerArgs args;
  parseArgs(&args, argc, argv);

  return server(&args);
}
