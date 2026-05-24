#include <arpa/inet.h>
#include <getopt.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/**
 * Project 1 starter code
 * All parts needed to be changed/added are marked with TODO
 */

#define BUFFER_SIZE 1024
#define DEFAULT_SERVER_PORT 8081
#define DEFAULT_REMOTE_HOST "131.179.176.34"
#define DEFAULT_REMOTE_PORT 5001

struct server_app {
  // Parameters of the server
  // Local port of HTTP server
  uint16_t server_port;

  // Remote host and port of remote proxy
  char *remote_host;
  uint16_t remote_port;
};

// The following function is implemented for you and doesn't need
// to be change
void parse_args(int argc, char *argv[], struct server_app *app);

// The following functions need to be updated
void handle_request(struct server_app *app, int client_socket);
void serve_local_file(int client_socket, const char *path);
void proxy_remote_file(struct server_app *app, int client_socket,
                       const char *path);

// The main function is provided and no change is needed
int main(int argc, char *argv[]) {
  struct server_app app;
  int server_socket, client_socket;
  struct sockaddr_in server_addr, client_addr;
  socklen_t client_len;
  int ret;

  parse_args(argc, argv, &app);

  server_socket = socket(AF_INET, SOCK_STREAM, 0);
  if (server_socket == -1) {
    perror("socket failed");
    exit(EXIT_FAILURE);
  }

  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons(app.server_port);

  // The following allows the program to immediately bind to the port in case
  // previous run exits recently
  int optval = 1;
  setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

  if (bind(server_socket, (struct sockaddr *)&server_addr,
           sizeof(server_addr)) == -1) {
    perror("bind failed");
    exit(EXIT_FAILURE);
  }

  if (listen(server_socket, 10) == -1) {
    perror("listen failed");
    exit(EXIT_FAILURE);
  }

  printf("Server listening on port %d\n", app.server_port);

  while (1) {
    client_socket =
        accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
    if (client_socket == -1) {
      perror("accept failed");
      continue;
    }

    printf("Accepted connection from %s:%d\n", inet_ntoa(client_addr.sin_addr),
           ntohs(client_addr.sin_port));
    handle_request(&app, client_socket);
    close(client_socket);
  }

  close(server_socket);
  return 0;
}

void parse_args(int argc, char *argv[], struct server_app *app) {
  int opt;

  app->server_port = DEFAULT_SERVER_PORT;
  app->remote_host = NULL;
  app->remote_port = DEFAULT_REMOTE_PORT;

  while ((opt = getopt(argc, argv, "b:r:p:")) != -1) {
    switch (opt) {
    case 'b':
      app->server_port = atoi(optarg);
      break;
    case 'r':
      app->remote_host = strdup(optarg);
      break;
    case 'p':
      app->remote_port = atoi(optarg);
      break;
    default: /* Unrecognized parameter or "-?" */
      fprintf(
          stderr,
          "Usage: server [-b local_port] [-r remote_host] [-p remote_port]\n");
      exit(-1);
      break;
    }
  }

  if (app->remote_host == NULL) {
    app->remote_host = strdup(DEFAULT_REMOTE_HOST);
  }
}

void handle_request(struct server_app *app, int client_socket) {
  char buffer[BUFFER_SIZE];
  ssize_t bytes_read;

  // Read the request from HTTP client
  // Note: This code is not ideal in the real world because it
  // assumes that the request header is small enough and can be read
  // once as a whole.
  // However, the current version suffices for our testing.
  bytes_read = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
  if (bytes_read <= 0) {
    return; // Connection closed or error
  }

  buffer[bytes_read] = '\0';
  // copy buffer to a new string
  char *request = malloc(strlen(buffer) + 1);
  strcpy(request, buffer);

  // TODO: Parse the header and extract essential fields, e.g. file name -- John
  // Hint: if the requested path is "/" (root), default to index.html

  // parses the header for the filename.
  char *ptr = malloc(strlen(buffer) + 1);
  ptr = strtok(request, "/");
  ptr = strtok(NULL, " ");

  // if the filename is /, uses index.html instead
  if (!strcmp(ptr, "/"))
    ptr = "index.html";

  // since URL's replace all spaces with "%20", this next section goes through
  // the og file name and manually replaces all "%20"'s with " "
  char file_name[strlen(ptr) + 1];
  char og_file_name[strlen(ptr) + 1];
  strcpy(og_file_name, ptr);
  file_name[0] = ' ';
  file_name[1] = '\0';
  int j = 0;
  bool notEsc = true;

  for (int i = 0; i < strlen(og_file_name); i++) {
    file_name[j] = og_file_name[i];
    if (strstr(file_name, "%20") && notEsc) {
      file_name[j] = 'f';
      file_name[j - 1] = 'f';
      file_name[j - 2] = ' ';
      j -= 2;
    }
    if (strstr(file_name, "%25")) {
      notEsc = false;
      file_name[j] = 'f';
      file_name[j - 1] = 'f';
      file_name[j - 2] = '%';
      j -= 2;
    }
    j++;
  }
  file_name[j] = '\0';

  // TODO: Implement proxy and call the function under condition -- Jeremy
  // specified in the spec
  // video server if request for .ts file
  const char *extension = strrchr(file_name, '.');
  if (extension && !strcmp(extension, ".ts")) {
    proxy_remote_file(app, client_socket, buffer);
  } else {
    serve_local_file(client_socket, file_name);
  }
}

void serve_local_file(int client_socket, const char *path) {
  // TODO: Properly implement serving of local files -- John
  // The following code returns a dummy response for all requests
  // but it should give you a rough idea about what a proper response looks
  // like What you need to do (when the requested file exists):
  // * Open the requested file
  // * Build proper response headers (see details in the spec), and send them
  // * Also send file content
  // (When the requested file does not exist):
  // * Generate a correct response; Example below
  /*response = "HTTP/1.0 200 OK\r\n"
              "Content-Type: text/plain; charset=UTF-8\r\n"
              "Content-Length: 15\r\n"
              "\r\n"
              "File found";*/
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    // File not found, send a 404 response
    const char *not_found_response = "HTTP/1.0 404 Not Found\r\n"
                                     "Content-Type: text/plain\r\n"
                                     "Content-Length: 13\r\n"
                                     "\r\n"
                                     "404 Not Found";
    send(client_socket, not_found_response, strlen(not_found_response), 0);
    return;
  }

  // Calculate the content length
  fseek(file, 0, SEEK_END);
  long content_length = ftell(file);
  fseek(file, 0, SEEK_SET);

  char content_type[128] = "application/octet-stream";

  // Determine content type based on file extension
  const char *extension = strrchr(path, '.');
  if (extension != NULL) {
    if (strcmp(extension, ".txt") == 0) {
      strcpy(content_type, "text/plain; charset=UTF-8");
    } else if (strcmp(extension, ".html") == 0) {
      strcpy(content_type, "text/html; charset=UTF-8");
    } else if (strcmp(extension, ".jpg") == 0 ||
               strcmp(extension, ".jpeg") == 0) {
      strcpy(content_type, "image/jpeg");
    }
  }

  // Create the response header
  char response_header[BUFFER_SIZE];
  snprintf(response_header, BUFFER_SIZE,
           "HTTP/1.0 200 OK\r\n"
           "Content-Type: %s\r\n"
           "Content-Length: %ld\r\n\r\n",
           content_type, content_length);

  send(client_socket, response_header, strlen(response_header), 0);

  char buffer[BUFFER_SIZE];
  size_t bytes_read;
  while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
    send(client_socket, buffer, bytes_read, 0);
  }

  fclose(file);
}

void proxy_remote_file(struct server_app *app, int client_socket,
                       const char *request) {
  // TODO: Implement proxy request and replace the following code -- Jeremy
  // What's needed:
  // * Connect to remote server (app->remote_server/app->remote_port)
  // * Forward the original request to the remote server
  // * Pass the response from remote server back
  // Bonus:
  // * When connection to the remote server fail, properly generate
  // HTTP 502 "Bad Gateway" response

  char remote_fail[] = "HTTP/1.0 502 Bad Gateway\r\n\r\n";

  int remote_socket = socket(AF_INET, SOCK_STREAM, 0);
  if (remote_socket == -1) {
    send(client_socket, remote_fail, strlen(remote_fail), 0);
    perror("socket failed");
    exit(EXIT_FAILURE);
  }

  struct sockaddr_in remote_addr;
  remote_addr.sin_family = AF_INET;
  remote_addr.sin_addr.s_addr = inet_addr(app->remote_host);
  remote_addr.sin_port = htons(app->remote_port);

  if (connect(remote_socket, (struct sockaddr *)&remote_addr,
              sizeof(remote_addr)) == -1) {
    send(client_socket, remote_fail, strlen(remote_fail), 0);
    perror("connect failed");
    exit(EXIT_FAILURE);
  }

  if (send(remote_socket, request, strlen(request), 0) == -1) {
    send(client_socket, remote_fail, strlen(remote_fail), 0);
    perror("send failed");
    exit(EXIT_FAILURE);
  }

  char response[BUFFER_SIZE];
  ssize_t bytes_read;
  while ((bytes_read = recv(remote_socket, response, BUFFER_SIZE, 0)) > 0) {
    send(client_socket, response, bytes_read, 0);
  }
  if (bytes_read == -1) {
    send(client_socket, remote_fail, strlen(remote_fail), 0);
    perror("recv failed");
    exit(EXIT_FAILURE);
  }

  close(remote_socket);
}
