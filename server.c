#include "helper.h"
#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  int pfd_size = 5; // start with room for 5 connections
  int pfd_count = 0;
  struct pollfd *pfds = malloc(sizeof(*pfds) * pfd_size);
  struct sigaction sa;

  int listener_sd = get_listener_socket_descriptor();

  if (listener_sd == -1) {
    perror("listener");
    exit(1);
  }

  // add listener to set
  pfds[0].fd = listener_sd;
  pfds[0].events = POLLIN;

  pfd_count = 1;

  puts("server: waiting for connections");

  while (1) {
    // -1 = wait indefinitly until event occurs
    int total_revents = poll(pfds, pfd_count, -1);

    if (total_revents == -1) {
      perror("poll");
      exit(1);
    }

    process_socket_events(&pfds, &pfd_count, &pfd_size, listener_sd);
  }

  free(pfds);
}
