#include "app.h"
#include <stdio.h>


int client_count = 0;
Client clients[MAX_CLIENT];

void add_client(int fd) {
	if (client_count < MAX_CLIENT) {
		clients[client_count].fd = fd;
		clients[client_count].has_name = 0;
		memset(clients[client_count].name, 0, MAX_NAME);
		client_count++;
	}
}

void remove_client(int fd) {
	for (int i = 0; i < client_count; i++) {
		if (clients[i].fd == fd) {

			for (int j = i; j < client_count - 1; j++) {
				clients[j] = clients[j + 1];
			}

			client_count--;
			break;
		}
	}
}

Client* find_client(int fd) {
	for (int i = 0; i < client_count; i++) {

		// client found with the specified fd
		if (clients[i].fd == fd) {
			return &clients[i];
		}

	}
	return NULL;
}

void cleanup_client(int fd)
{
	Client *client = find_client(fd);

	// send leave system message
	send_leave_message(client);

	// clean up
	remove_client(fd);
	close(fd);
}

void broadcast_message(int sender_fd, const char *message) {
	Client *sender = find_client(sender_fd);

	// not found? just ignore it
	if (!sender || !sender->has_name)
		return;

	// displaying the name:message
	// example of name: example of message
	// 10 is a safety to prevent buffer overflow
	char msgbuf[MAX_READ + MAX_NAME + 10];
	snprintf(msgbuf, sizeof(msgbuf), "%s: %s\n", sender->name, message);

	for (int i = 0; i < client_count; i++) {
		// send the message and ignore sender to prevent sending message to themselves
		if (clients[i].fd != sender_fd && clients[i].has_name) {
			ssize_t msg_sent = send(clients[i].fd, msgbuf, strlen(msgbuf), 0);

			if (msg_sent < 0) {
				printf("Failed to send message to all FD(s)\n");
				continue;
			}
		}
	}
}

void system_message(int type, const char *name) {
	char msgtype[10];

	// write system message type
	if (type == MSG_JOIN)
		snprintf(msgtype, sizeof(msgtype), "%s", "joined");
	else if (type == MSG_LEAVE)
		snprintf(msgtype, sizeof(msgtype), "%s", "left");
	else
		snprintf(msgtype, sizeof(msgtype), "%s", "<unknown>");

	// e.g: 「 ambatukam joined the chat 」
	char msg[MAX_NAME + 50];
	snprintf(msg, sizeof(msg), "「 %s %s the chat 」\n", name, msgtype);

	for (int i = 0; i < client_count; i++) {
		if (clients[i].has_name) {
			ssize_t system_sent = send(clients[i].fd, msg, strlen(msg), 0);

			if (system_sent < 0) {
				printf("Failed to send system message\n");
				continue;
			}
		}
	}
}

void send_join_message(Client *client)
{
	system_message(MSG_JOIN, client->name);
}

void send_leave_message(Client *client)
{
	if (client && client->has_name) {
		system_message(MSG_LEAVE, client->name);
		printf("%s disconnected.\n", client->name);
	}
}
