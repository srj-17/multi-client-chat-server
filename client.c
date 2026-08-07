#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "Usage: client hostname\n");
    exit(1);
  }

  struct addrinfo hints, *res, *r;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;

  int status;

  if ((status = getaddrinfo(argv[1], "3490", &hints, &res) != 0)) {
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

    // INFO: no need to call bind cause we don't care
    // about the local port we use (so, no need to bind
    // the socket descriptor to any specific port)
    if (connect(sd, r->ai_addr, r->ai_addrlen) == -1) {
      perror("connection error");
      continue;
    }

    // NOTE: this isn't necessay for our loopback server ip
    // we could just use gethostname() to get the ip address
    struct sockaddr peer_addr;
    socklen_t peer_addr_len = sizeof(peer_addr);
    getpeername(sd, &peer_addr, &peer_addr_len);
    char peer_ip_addr[INET_ADDRSTRLEN];
    inet_ntop(peer_addr.sa_family, &peer_addr, peer_ip_addr, peer_addr_len);
    printf("Connection created to remote host: %s\n", peer_ip_addr);

    break;
  }

  printf("receiving bytes...\n");

  char receive_buf[100];
  while (1) {
    int received_bytes = recv(sd, receive_buf, sizeof(receive_buf), 0);
    if (received_bytes == -1) {
      perror("receive");
      exit(1);
    } else if (received_bytes == 0) {
      printf("connection closed by remote host\n");
      exit(1);
    }

    printf("Message from remote peer: %s\n", receive_buf);
  }
}
