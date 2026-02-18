#ifndef _EPOLL_CLIENT_H
#define _EPOLL_CLIENT_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/epoll.h>

#define PORT 		    9341
#define BUFFER_SIZE 	1024
#define MAX_NAME	    50


struct Client {
	int fd;
	char name[MAX_NAME];
	// 0 = waiting for name,
	// 1 = has name
	int has_name;
    size_t namelen;
};

void sigint_handler(int sig);
int create_socket(struct sockaddr_in *server_addr);


#endif
