#include "server.h"
#include "app.h"

int create_socket(struct sockaddr_in *server_addr)
{
	// create a socket with IPv4 with TCP stream and non blocking
	int server_sock = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);

	if (server_sock == -1) {
		perror("socket");
		return -1;
	}

	memset(server_addr, 0, sizeof(*server_addr));

	// populate server address struct
	server_addr->sin_family = AF_INET; // IPv4 family
	server_addr->sin_addr.s_addr = INADDR_ANY;
	server_addr->sin_port = htons(PORT);

	// setting socket option to reuse address
	int opt = 1;
	if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
		perror("setsockopt");
		return -1;
	}

	// bind the server socket
	if (bind(server_sock, (struct sockaddr *)server_addr,
			sizeof(*server_addr)) == -1) {
		perror("bind");
		goto err_close;
	}

	// listen to server socket
	if (listen(server_sock, SOMAXCONN) == -1) {
		perror("listen");
		goto err_close;
	}

	return server_sock;

err_close:
	close(server_sock);
	return -1;
}

int create_epoll1(int server_sock, struct epoll_event *event)
{
	// create epoll fd
	int epollfd = epoll_create1(0);

	if (epollfd == -1) {
		perror("epoll_create1");
		goto clean;
	}

	// report event if there is data in the buffer
	event->events = EPOLLIN;
	// server socket fd
	event->data.fd = server_sock;

	// add an entry (server socket fd) to the epoll fd
	if (epoll_ctl(epollfd, EPOLL_CTL_ADD, server_sock, event) == -1) {
		perror("epoll_ctl");
		goto clean;
	}

	return epollfd;

clean:
	close(server_sock);
	return -1;
}

int setup_connection(int conn, struct epoll_event *event, int epollfd)
{
	// report event if there is data in the buffer and
	// only report event when new data arrives
	event->events = EPOLLIN | EPOLLET;
	// accepted connection fd
	event->data.fd = conn;

	// add an entry (connection socket fd) to the epoll fd
	int epctl = epoll_ctl(epollfd, EPOLL_CTL_ADD, conn, event);

	if (epctl == -1) {
		perror("epoll_ctl");
		return -1;
	}

	// add client to struct list
	add_client(conn);

	// send prompt username
	const char *prompt = "Enter your name: ";
	ssize_t prompt_sent = send(conn, prompt, strlen(prompt), 0);

	if (prompt_sent < 0) {
		printf("Failed to send username prompt\n");
		return -1;
	}

	return 0;
}

int handle_error(int fd)
{
	// if socket is not ready, just ignore it
	if (errno == EAGAIN)
		return errno;

	// connection reset by peer (client disconnected)
	if (errno == ECONNRESET) {
		Client *client = find_client(fd);

		// send a leave system message
		send_leave_message(client);
	}

	remove_client(fd);
	close(fd);

	return errno;
}

int handle_new_connection(struct connection_state *state,
			struct epoll_event *event)
{
	// accept client connection
	int conn = accept(state->server_sock, state->client_addr,
			&state->addrlen);

	if (conn == -1) {
		perror("accept");
		return -1;
	}

	// setup event, client object, and ask for client's username
	int ret = setup_connection(conn, event, state->epollfd);

	if (ret == -1) {
		close(conn);
		return -1;
	}

	printf("New connection accepted: %d\n", conn);

	return 0;
}

int handle_message(int fd)
{
	char buffer[MAX_READ] = {0};
	int breads = read(fd, buffer, MAX_READ -1);

	if (breads < 0) {
		// handle all known errors.
		int ret = handle_error(fd);

		if (ret == EAGAIN)
			return ret;

	} else if (breads == 0) {
		// client has been disconnected
		// free client!
		cleanup_client(fd);

	} else {
		buffer[breads] = '\0';

		// remove newline
		if (buffer[breads - 1] == '\n')
			buffer[breads - 1] = '\0';

		Client *client = find_client(fd);

		// client not found? continue next cycle
		if (!client)
			return EAGAIN;

		if (!client->has_name) {
			// joined the chat event
			strncpy(client->name, buffer, MAX_NAME - 1);
			client->name[MAX_NAME - 1] = '\0';
			client->has_name = 1;
			send_join_message(client);

		} else {
			// send message to all fds except the sender
			broadcast_message(fd, buffer);
		}
	}

	return 0;
}


int epolling(struct connection_state *state, struct epoll_event *events)
{
	int nfds;

	for (;;) {
		// wait for an event in epoll with infinite timeout (-1)
		nfds = epoll_wait(state->epollfd, events, MAX_EVENTS, -1);

		if (nfds == -1) {
			perror("epoll_wait");
			break;
		}

		for (int i = 0; i < nfds; i++) {
			// is current event fd come from server's socket?
			if (events[i].data.fd == state->server_sock) {
				// accept the client connection.
				int ret = handle_new_connection(state,
								&events[i]);
				if(ret < 0) {
					perror("handle_new_connection");
				}
			} else {
				// handle message events
				int fd = events[i].data.fd;
				int ret = handle_message(fd);

				if (ret == EAGAIN)
					continue;
			}
		}
	}

	close(state->server_sock);
	close(state->epollfd);

	return 0;
}

int main(void)
{
	struct sockaddr_in server_addr, client_addr;
	struct epoll_event event, events[MAX_EVENTS];

	socklen_t addrlen = sizeof(client_addr);

	int server_sock = create_socket(&server_addr);

	if (server_sock == -1)
		return -1;

	signal(SIGPIPE, SIG_IGN);

	int epollfd = create_epoll1(server_sock, &event);

	if (epollfd == -1)
		return -1;

	printf("Server running on port %d...\n", PORT);

	struct connection_state state = {
		.server_sock = server_sock,
		.epollfd     = epollfd,
		.client_addr = (struct sockaddr *)&client_addr,
		.addrlen     = addrlen,
	};

	int status = epolling(&state, events);

	if (status == -1)
		return -1;

	return 0;
}
