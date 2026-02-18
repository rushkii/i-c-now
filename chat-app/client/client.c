#include "client.h"


volatile sig_atomic_t running = 1;

void sigint_handler(int sig)
{
	(void)sig;
	running = 0;
	printf("\n");
}

void create_sigint()
{
	struct sigaction sa;
	sa.sa_handler = sigint_handler;
	sa.sa_flags = 0;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGINT, &sa, NULL);
}

int create_socket(struct sockaddr_in *server_addr)
{
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);

	if (sockfd < 0) {
		errno = -sockfd;
		return -sockfd;
	}

	memset(server_addr, 0, sizeof(*server_addr));

	// ipv4 or ipv6 family
	server_addr->sin_family = AF_INET;
	// convert readable port to binary
	server_addr->sin_port = htons(PORT);

	// convert readable IP address from readable to binary
	int ret = inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);
	if (ret <= 0) {
		errno = -ret;
		return -ret;
	}

	// connect to server socket
	int conn = connect(sockfd, (struct sockaddr *)server_addr,
				sizeof(*server_addr));

	if (conn < 0) {
		errno = -conn;
		return -1;
	}

	return sockfd;
}

int setup_epoll(int sockfd, struct epoll_event *event)
{
	// create epoll fd
	int epollfd = epoll_create1(0);

	if (epollfd == -1) {
		errno = -epollfd;
		close(sockfd);
		return -1;
	}

	// report event if there is data in the buffer
	event->events = EPOLLIN;
	// stdin fd
	event->data.fd = STDIN_FILENO;

	int epctl;

	// add an entry (stdin fd) to the epoll fd
	epctl = epoll_ctl(epollfd, EPOLL_CTL_ADD, STDIN_FILENO, event);

	if (epctl == -1) {
		errno = -epollfd;
		goto clean;
	}

	// report event if there is data in the buffer
	event->events = EPOLLIN;
	// client socket fd
	event->data.fd = sockfd;

	// add an entry (client socket fd) to the epoll fd
	epctl = epoll_ctl(epollfd, EPOLL_CTL_ADD, sockfd, event);

	if (epctl == -1) {
		errno = -epollfd;
		goto clean;
	}

	return epollfd;

clean:
	close(sockfd);
	close(epollfd);
	return -1;

}

int read_server_message(int sockfd, char *buffer)
{
	// read server message
	int n = read(sockfd, buffer, BUFFER_SIZE - 1);

	if (n <= 0) {
		printf("\nServer disconnected.\n");
		running = 0;
		return -1;
	}

	// null-termination
	buffer[n] = '\0';

	// clear current line and print server message
	printf("\r\033[K%s", buffer);
	fflush(stdout);

	return 0;
}

int ask_user_input(struct Client *client, char *buffer)
{
	// get user input
	if (fgets(buffer, BUFFER_SIZE, stdin) != NULL) {
		// send the message to server
		ssize_t sent = send(client->fd, buffer, strlen(buffer), 0);

		if (sent < 0) {
			printf("Failed to send message to the server\n");
			return -1;
		}

		// if this was the first message, store the username
		if (client->has_name) {
			return -1;
		}

		// remove newline
		buffer[strcspn(buffer, "\n")] = '\0';
		strncpy(client->name, buffer, client->namelen - 1);
		client->name[client->namelen - 1] = '\0';
		client->has_name = 1;
	} else {
		running = 0;
		return -2;
	}

	return 0;
}

int main() {
	struct sockaddr_in server_addr;
	struct epoll_event event;

	char recv_buf[BUFFER_SIZE] = {0};
	char send_buf[BUFFER_SIZE] = {0};

	int sockfd = create_socket(&server_addr);

	if (sockfd < 0) {
		perror("create_socket");
		return -1;
	}

	struct Client client = {
		.fd		= sockfd,
		.name		= {0},
		.has_name	= 0,
		.namelen	= MAX_NAME
	};

	// handle SIGINT interruption (Ctrl+C)
	create_sigint();

	// setup epoll
	int epollfd = setup_epoll(sockfd, &event);

	if (epollfd < 0) {
		perror("setup_epoll");
		return -1;
	}

	// event array for epoll_wait
	struct epoll_event events[2];

	while (running) {
		// display prompt at start of loop if user has name
		if (client.has_name) {
			printf("%s: ", client.name);
			fflush(stdout);
		}

		// wait for events on stdin or socket
		int nfds = epoll_wait(epollfd, events, 2, -1);

		if (nfds == -1) {
			// signal interrupted error
			if (errno == EINTR)
				continue;

			perror("epoll_wait");
			break;
		}

		for (int i = 0; i < nfds; i++) {
			if (events[i].data.fd == sockfd) {

				// read server message
				if (read_server_message(sockfd, recv_buf) == -1) {
					goto done;
				}

			} else if (events[i].data.fd == STDIN_FILENO) {

				// user input prompt
				int ret = ask_user_input(&client, send_buf);

				if (ret == -1) {
					continue;
				}
				else if (ret == -2) {
					goto done;
				} else {
					continue;
				}
			}
		}
	}

done:
	close(sockfd);
	close(epollfd);

	printf("Disconnected from chat\n");

	return 0;
}
