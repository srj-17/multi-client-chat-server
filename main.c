#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>

int main() {
  char ip4[INET_ADDRSTRLEN];
  struct sockaddr_in sa;
  struct sockaddr_in6 sa6;

  int tempr = inet_pton(AF_INET, "192.168.18.7", &sa.sin_addr);
  if (tempr > 0) {
    printf("%u ", sa.sin_addr.s_addr);

    printf("the required internet address is %s\n", ip4);
  } else {
    printf("error somethig something");
  }
}
