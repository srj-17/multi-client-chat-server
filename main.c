#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>

int main() {
  struct addrinfo hints;
  struct addrinfo *servinfo;
  int status;
  if ((status = getaddrinfo(NULL, "3490", &hints, &servinfo)) != 0) {
    fprintf(stderr, "Error when getting address info: %s",
            gai_strerror(status));
    exit(1);
  }

  int addresses_found = 0;
  while (servinfo != NULL) {
    char ip4[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &servinfo->ai_addr, ip4, INET_ADDRSTRLEN);
    int port = ((struct sockaddr_in *)(servinfo->ai_addr))->sin_port;
    addresses_found++;
    fprintf(stdout, "Address %d found: %s and port %d\n", addresses_found, ip4,
            port);
    fprintf(stdout, "Trying to bind to address %s\n", ip4);
    int sd = socket(servinfo->ai_family, servinfo->ai_socktype,
                    servinfo->ai_protocol);
    if ((status = bind(sd, servinfo->ai_addr, servinfo->ai_addrlen)) == 0) {
      fprintf(stdout, "Socket bound to address %s\n", ip4);
      if (listen(sd, 2) == 0) {
        fprintf(stdout, "Waiting for connection on address: %s\n...", ip4);

        struct sockaddr_in peer_socket;
        socklen_t peer_socket_size = sizeof(peer_socket);
        if (accept(sd, (struct sockaddr *)&peer_socket, &peer_socket_size) ==
            0) {
          inet_ntop(AF_INET, &peer_socket.sin_addr, ip4, INET_ADDRSTRLEN);
          fprintf(stdout, "Connection accepted to peer from ip: %s", ip4);
        }
      }

      break;
    }
    fprintf(stdout, "Failed, trying next address\n");

    servinfo = servinfo->ai_next;
  }
}
