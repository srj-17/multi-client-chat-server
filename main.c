#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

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

  for (r = res; r != NULL; r = r->ai_next) {
    int sd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
    if (sd == -1) {
      perror("socket creation error");
      continue;
    }

    if (bind(sd, r->ai_addr, r->ai_addrlen) == -1) {
      perror("Error on binding");
      continue;
    }

    if (listen(sd, BACKLOG) == -1) {
      perror("listen");
      continue;
    }

    int ip_addr_len =
        r->ai_family == AF_INET ? INET_ADDRSTRLEN : INET6_ADDRSTRLEN;
    char ip_str[ip_addr_len];
    inet_ntop(r->ai_family, r->ai_addr, ip_str, r->ai_addrlen);
    printf("Listening on address: %s, port: %s", ip_str, MY_PORT);

    struct sockaddr_storage peer_sockaddr;
    socklen_t peer_sock_len = sizeof(peer_sockaddr);

    // INFO: peer_sockaddr will be used for further communication
    // with this pair. the sd will keep listening for new connections
    int peer_fd = accept(sd, (struct sockaddr *)&peer_sockaddr, &peer_sock_len);

    char *message = "Hello, from the server!";
    int len, bytes_sent;
    send(peer_fd, message, strlen(message), 0);
    printf("sent to client: %s", message);
  }
}
