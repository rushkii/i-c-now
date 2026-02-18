#ifndef _SERVER_H
#define _SERVER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>

#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>

#define MAX_EVENTS 	1024
#define PORT		9341

struct connection_state {
	int server_sock;
	int epollfd;
	struct sockaddr *client_addr;
	socklen_t addrlen;
};

int create_socket(struct sockaddr_in *server_addr);
int create_epoll1(int server_sock, struct epoll_event *event);
int epolling(struct connection_state *state, struct epoll_event *event);
int setup_connection(int conn, struct epoll_event *event, int epollfd);
int handle_error(int fd);
int handle_new_connection(struct connection_state *state,
			struct epoll_event *event);
int handle_message(int fd);

#endif
