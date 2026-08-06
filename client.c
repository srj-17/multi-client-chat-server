#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
int main(int argc, char *argv[]) {
  struct addrinfo hints, *res, *r;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;

  int status;

  if ((status = getaddrinfo("www.example.com", "3490", &hints, &res) != 0)) {
    printf("Error on gai: %s\n", gai_strerror(status));
    exit(1);
  }

  for (r = res; r != NULL; r = r->ai_next) {
    int sd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
    if (sd == -1) {
      perror("socket creation error");
      continue;
    }

    // INFO: no need to call bind cause we don't care
    // about the local port we use (so, no need to bind
    // the socket descriptor to any specific port)
    if (connect(sd, r->ai_addr, r->ai_addrlen) == -1) {
      perror("connection error");
      continue;
    }

    printf("Connected to remote host");
  }
}
