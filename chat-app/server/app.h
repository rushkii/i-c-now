#ifndef _APP_H
#define _APP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>


#define MAX_CLIENT 	100000
#define MAX_READ	1024
#define MAX_NAME	50

#define MSG_JOIN    1
#define MSG_LEAVE   2


typedef struct {
	int fd;
	char name[MAX_NAME];
	// 0 = waiting for name,
	// 1 = has name
	int has_name;
} Client;


void add_client(int fd);
void remove_client(int fd);
Client* find_client(int fd);
void cleanup_client(int fd);
void broadcast_message(int sender_fd, const char *message);
void system_message(int type, const char *name);
void send_join_message(Client *client);
void send_leave_message(Client *client);

#endif
