#ifndef HELPER_H
#define HELPER_H
#define MY_PORT "3490"

#include <netinet/in.h>
#include <sys/poll.h>

#define BACKLOG 10
#define BUF_SIZE 256
#define N_POLLED_FDS 2

void print_prompt();

void clear_curr_line();

void *get_in_addr(struct sockaddr *sa);

int get_listener_socket_descriptor();

void add_to_pfds(int new_client_sd, struct pollfd **pfds, int *pfd_size,
                 int *pfd_count);

void handle_new_connection(int listener_sd, struct pollfd **pfds, int *pfd_size,
                           int *pfd_count);

void delete_from_pfds(struct pollfd *pfds, int *pfd_count, int *pfd_index);

void handle_client_data(int listener_sd, struct pollfd *pfds, int *pfd_count,
                        int *pfd_index);

void process_socket_events(struct pollfd **pfds, int *pfd_count, int *pfd_size,
                           int listener_sd);

#endif // !HELPER_H
