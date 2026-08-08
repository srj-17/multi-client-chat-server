#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 256
#define N_POLLED_FDS 2

void print_prompt() {
  printf("me: ");
  fflush(stdout);
}

void clear_curr_line() {
  printf("\r\x1b[2K");
  fflush(stdout);
}

void *get_in_addr(struct sockaddr *sa) {
  if (sa->sa_family == AF_INET) {
    return &((struct sockaddr_in *)sa)->sin_addr;
  }

  return &((struct sockaddr_in6 *)sa)->sin6_addr;
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "Usage: client hostname\n");
    exit(1);
  }

  struct addrinfo hints, *res, *r;

  struct pollfd pfds[N_POLLED_FDS];

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;

  int status;

  if ((status = getaddrinfo(argv[1], "3490", &hints, &res)) != 0) {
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

    // INFO: no need to call bind cause we don't care
    // about the local port we use (so, no need to bind
    // the socket descriptor to any specific port)
    if (connect(sd, r->ai_addr, r->ai_addrlen) == -1) {
      perror("connection error");
      continue;
    }

    break;
  }

  if (r == NULL) {
    fprintf(stderr, "client: failed to connect\n");
    exit(1);
  }

  // NOTE: this isn't necessay for our loopback server ip
  // we could just use gethostname() to get the ip address
  char str_ip_addr[INET6_ADDRSTRLEN];
  if (inet_ntop(r->ai_family, get_in_addr(r->ai_addr), str_ip_addr,
                sizeof(str_ip_addr)) == NULL) {
    perror("inet_ntop");
  }
  printf("Connection created to remote host: %s\n", str_ip_addr);

  freeaddrinfo(res);

  // for user inputs to send
  pfds[0].fd = 0; // stdin
  pfds[0].events = POLLIN;

  pfds[1].fd = sd;
  pfds[1].events = POLLIN;

  char receive_buf[BUF_SIZE];
  char send_buf[BUF_SIZE];
  while (1) {
    print_prompt();
    int events_occured = poll(pfds, N_POLLED_FDS, -1);

    if (events_occured == -1) {
      perror("poll");
      exit(1);
    }

    if (pfds[0].revents & POLLIN) { // user typed some data
      if (fgets(send_buf, sizeof(send_buf), stdin) == NULL) {
        continue;
      }

      send_buf[strcspn(send_buf, "\n\r")] = '\0';

      pfds[1].events |= POLLOUT; // lookout for clear socket to send data
    }

    // in case of socket error (RST from server), conn closed (FIN sent)
    // or fd invalid / not open
    if (pfds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) {
      fprintf(stderr, "client: connection closed by the remote host\n");
      exit(1);
    }

    if (pfds[1].revents & POLLIN) {
      clear_curr_line();

      int received_bytes = recv(sd, receive_buf, sizeof(receive_buf) - 1, 0);

      if (received_bytes == -1) {
        perror("receive");
        exit(1);
      } else if (received_bytes == 0) {
        printf("client: connection closed by remote host\n");
        exit(1);
      }

      receive_buf[received_bytes] = '\0'; // in case full string not received

      printf("server: %s\n", receive_buf);
    }

    if (pfds[1].revents & POLLOUT) { // socket is clear (we can send data)
      clear_curr_line();

      if (send(pfds[1].fd, send_buf, strlen(send_buf), 0) == -1) {
        perror("send");
        exit(1);
      }

      pfds[1].events &= ~POLLOUT; // don't block for this event anymore
    }
  }

  close(sd);
}
