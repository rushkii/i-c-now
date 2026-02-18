# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -O2
LDFLAGS =

# Directories
SERVER_DIR = server
CLIENT_DIR = client

# Output binaries
SERVER_BIN = chat_server
CLIENT_BIN = chat_client

# Server source files
SERVER_SRCS = $(SERVER_DIR)/server.c $(SERVER_DIR)/app.c
SERVER_OBJS = $(SERVER_SRCS:.c=.o)

# Client source files
CLIENT_SRCS = $(CLIENT_DIR)/client.c
CLIENT_OBJS = $(CLIENT_SRCS:.c=.o)

# Default target: build both
all: $(SERVER_BIN) $(CLIENT_BIN)

# Build server
$(SERVER_BIN): $(SERVER_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Server built successfully!"

# Build client
$(CLIENT_BIN): $(CLIENT_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Client built successfully!"

# Compile .c files to .o files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Individual targets
server: $(SERVER_BIN)

client: $(CLIENT_BIN)

# Clean build artifacts
clean:
	rm -f $(SERVER_OBJS) $(CLIENT_OBJS) $(SERVER_BIN) $(CLIENT_BIN)
	@echo "Cleaned build artifacts"

# Run server
run-server: $(SERVER_BIN)
	./$(SERVER_BIN)

# Run client
run-client: $(CLIENT_BIN)
	./$(CLIENT_BIN)

# Rebuild everything
rebuild: clean all

# Help message
help:
	@echo "Chat Application Makefile"
	@echo "========================="
	@echo "Targets:"
	@echo "  all         - Build server and client (default)"
	@echo "  server      - Build server only"
	@echo "  client      - Build client only"
	@echo "  clean       - Remove all built files"
	@echo "  rebuild     - Clean and build everything"
	@echo "  run-server  - Build and run server"
	@echo "  run-client  - Build and run client"
	@echo "  help        - Show this help message"

.PHONY: all server client clean rebuild run-server run-client help
