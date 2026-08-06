#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MY_PORT "3490"
#define BACKLOG 10

int main() {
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

  int sd;
  for (r = res; r != NULL; r = r->ai_next) {
    sd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
    if (sd == -1) {
      perror("socket creation error");
      continue;
    }

    // INFO: disable address in use errors
    int opt_enable = 1;
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt_enable, sizeof(opt_enable));

    if (bind(sd, r->ai_addr, r->ai_addrlen) == -1) {
      perror("Binding");
      continue;
    }

    printf("Socket bound\n");
    break;
  }

  if (listen(sd, BACKLOG) == -1) {
    perror("listen");
    exit(1);
  }

  int ip_addr_len =
      r->ai_family == AF_INET ? INET_ADDRSTRLEN : INET6_ADDRSTRLEN;
  char ip_str[ip_addr_len];
  inet_ntop(r->ai_family, r->ai_addr, ip_str, r->ai_addrlen);
  printf("Listening on address: %s, port: %s\n", ip_str, MY_PORT);

  struct sockaddr_storage peer_sockaddr;
  socklen_t peer_sock_len = sizeof(peer_sockaddr);

  // INFO: peer_sockaddr will be used for further communication
  // with this pair. the sd will keep listening for new connections
  int peer_sd = accept(sd, (struct sockaddr *)&peer_sockaddr, &peer_sock_len);

  char *message = "Server connected! Continue to chat!";
  int len, bytes_sent;
  len = strlen(message);
  bytes_sent = send(peer_sd, message, len, 0);
  if (bytes_sent == -1) {
    perror("error during sending");
    exit(1);
  }
  printf("sent %d bytes to client: %s\n", bytes_sent, message);

  char send_buf[100];
  while (1) {
    printf("server: ");
    if (fgets(send_buf, sizeof(send_buf), stdin) != NULL) {
      // remove newline from send_buf
      send_buf[strcspn(send_buf, "\r\n")] = '\0';

      if (strcmp(send_buf, "exit") == 0) {
        if (close(sd) == -1) {
          perror("close");
          exit(1);
        }

        printf("Connection closed");
        exit(1);
      }

      bytes_sent = send(peer_sd, send_buf, sizeof(send_buf), 0);
      if (bytes_sent == -1) {
        perror("error during sending");
        exit(1);
      }

      printf("sent %d bytes to client: %s\n", bytes_sent, send_buf);
    }
  }
}
