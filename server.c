#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MY_PORT "3490"
#define BACKLOG 10

void *get_in_addr(struct sockaddr *sa) {
  if (sa->sa_family == AF_INET) {
    return &((struct sockaddr_in *)sa)->sin_addr;
  }

  return &((struct sockaddr_in6 *)sa)->sin6_addr;
}

int get_listener_socket_descriptor() {
  struct addrinfo hints, *res, *r;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_flags = AI_PASSIVE;
  hints.ai_socktype = SOCK_STREAM;

  int status;

  if ((status = getaddrinfo(NULL, MY_PORT, &hints, &res)) != 0) {
    printf("Error on gai: %s\n", gai_strerror(status));
    exit(1);
  }

  int listener_sd;
  for (r = res; r != NULL; r = r->ai_next) {
    listener_sd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
    if (listener_sd == -1) {
      perror("socket creation error");
      continue;
    }

    // INFO: disable address in use errors
    int opt_enable = 1;
    if (setsockopt(listener_sd, SOL_SOCKET, SO_REUSEADDR, &opt_enable,
                   sizeof(opt_enable)) == -1) {
      perror("setsockopt");
      exit(1);
    }

    if (bind(listener_sd, r->ai_addr, r->ai_addrlen) == -1) {
      perror("server: binding");
      continue;
    }

    printf("server: socket bound\n");
    break;
  }

  freeaddrinfo(res);

  if (r == NULL) { // loop exists without binding to any addr
    fprintf(stderr, "Server failed to bind\n");
  }

  if (listen(listener_sd, BACKLOG) == -1) {
    perror("listen");
    exit(1);
  }

  return listener_sd;
}

void add_to_pfds(int new_client_sd, struct pollfd **pfds, int *pfd_size,
                 int *pfd_count) {
  if (*pfd_size == *pfd_count) {
    *pfd_size = (*pfd_size) * 2;
    *pfds = realloc(*pfds, *pfd_size);
  }

  (*pfds)[*pfd_count].fd = new_client_sd;
  (*pfds)[*pfd_count].events = POLLIN;
  (*pfds)[*pfd_count].revents = 0;

  (*pfd_count)++;
}

void handle_new_connection(int listener_sd, struct pollfd **pfds, int *pfd_size,
                           int *pfd_count) {
  struct sockaddr_storage peer_sockaddr;
  socklen_t peer_sock_len = sizeof(peer_sockaddr);

  int client_sd =
      accept(listener_sd, (struct sockaddr *)&peer_sockaddr, &peer_sock_len);

  add_to_pfds(client_sd, pfds, pfd_size, pfd_count);

  int ip_addr_len =
      peer_sockaddr.ss_family == AF_INET ? INET_ADDRSTRLEN : INET6_ADDRSTRLEN;
  char *ip_str = malloc(sizeof(char) * ip_addr_len);
  inet_ntop(peer_sockaddr.ss_family,
            get_in_addr((struct sockaddr *)&peer_sockaddr), ip_str,
            sizeof(peer_sockaddr));
  printf("server: got a connection from %s\n", ip_str);

  // first message confirming connection to the client
  char *message = "connected!";
  int len, bytes_sent;
  len = strlen(message);
  bytes_sent = send(client_sd, message, len, 0);
  if (bytes_sent == -1) {
    perror("send");
    exit(1);
  }
  printf("server: sent %d bytes to client: %s\n", bytes_sent, message);
}

void delete_from_pfds(struct pollfd *pfds, int *pfd_count, int *pfd_index) {
  pfds[*pfd_index] = pfds[*pfd_count - 1];
  (*pfd_count)--;
}

void handle_client_data(int listener_sd, struct pollfd *pfds, int *pfd_count,
                        int *pfd_index) {
  char buf[256];
  int received_bytes = recv(pfds[*pfd_index].fd, buf, sizeof(buf), 0);

  int sender_fd = pfds[*pfd_index].fd;

  if (received_bytes <= 0) {
    if (received_bytes == 0) {
      printf("server: connection for the socket %d closed\n", sender_fd);
    } else {
      perror("recv");
    }

    close(pfds[*pfd_index].fd);

    delete_from_pfds(pfds, pfd_count, pfd_index);

    // for the outer loop
    // handle the current index again (because last element was moved here)
    (*pfd_index)--;
  } else {
    printf("server: received %d bytes from fd %d: %.*s\n", received_bytes,
           sender_fd, received_bytes, buf);

    for (int i = 0; i < *pfd_count; i++) {
      int dest_fd = pfds[i].fd;

      if (dest_fd != listener_sd && dest_fd != sender_fd) {
        if (send(dest_fd, buf, received_bytes, 0) == -1) {
          perror("send");
        }
      }
    }
  }
}

void process_socket_events(struct pollfd **pfds, int *pfd_count, int *pfd_size,
                           int listener_sd) {
  for (int i = 0; i < *pfd_count; i++) {
    if ((*pfds)[i].revents & (POLLIN | POLLHUP)) {
      if ((*pfds)[i].fd == listener_sd) {
        handle_new_connection(listener_sd, pfds, pfd_size, pfd_count);
      } else {
        handle_client_data(listener_sd, *pfds, pfd_count, &i);
      }
    }
  }
}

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
