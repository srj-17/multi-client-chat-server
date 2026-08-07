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

void sigchild_handler(int s) {
  (void)s; // remove unused variable error

  int saved_errno = errno;

  while (waitpid(-1, NULL, WNOHANG) > 0)
    ; // wait till all the zombie child processes are removed from os pid table

  errno = saved_errno;
}

int main() {
  struct addrinfo hints, *res, *r;
  struct sigaction sa;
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
    if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt_enable,
                   sizeof(opt_enable)) == -1) {
      perror("setsockopt");
      exit(1);
    }

    if (bind(sd, r->ai_addr, r->ai_addrlen) == -1) {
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

  if (listen(sd, BACKLOG) == -1) {
    perror("listen");
    exit(1);
  }

  sa.sa_handler = sigchild_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags =
      SA_RESTART; // restart parent process without error after signal handling

  printf("server: waiting for connections\n");

  struct sockaddr_storage peer_sockaddr;
  socklen_t peer_sock_len = sizeof(peer_sockaddr);

  // accept connections from many clients
  while (1) {
    // INFO: peer_sockaddr will be used for further communication
    // with this pair. the sd will keep listening for new connections
    int peer_sd = accept(sd, (struct sockaddr *)&peer_sockaddr, &peer_sock_len);

    if (!fork()) {
      close(sd);

      int ip_addr_len = peer_sockaddr.ss_family == AF_INET ? INET_ADDRSTRLEN
                                                           : INET6_ADDRSTRLEN;
      char *ip_str = malloc(sizeof(char) * ip_addr_len);
      inet_ntop(peer_sockaddr.ss_family,
                get_in_addr((struct sockaddr *)&peer_sockaddr), ip_str,
                sizeof(peer_sockaddr));
      printf("server: got a connection from %s\n", ip_str);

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

      close(peer_sd);
    }
  }
}
