#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 64
#define PORT 8000
#define LISTEN_BACKLOG 32

#define handle_error(msg)                                                      \
  do {                                                                         \
    perror(msg);                                                               \
    exit(EXIT_FAILURE);                                                        \
  } while (0)

int total_message_count = 0;
int client_id_counter = 1;

pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t client_id_mutex = PTHREAD_MUTEX_INITIALIZER;

struct client_info {
  int cfd;
  int client_id;
};

void *handle_client(void *arg) {
  struct client_info *client = (struct client_info *)arg;

  int cfd = client->cfd;
  int client_id = client->client_id;

  free(client);

  char buf[BUF_SIZE];
  ssize_t num_read;

  // TODO: виводити повідомлення, отримані від клієнта
  // TODO: збільшувати total_message_count для кожного повідомлення
  while ((num_read = read(cfd, buf, BUF_SIZE - 1)) > 0) {
    buf[num_read] = '\0';

    pthread_mutex_lock(&count_mutex);
    total_message_count++;
    int current_count = total_message_count;
    pthread_mutex_unlock(&count_mutex);

    printf("Client %d | Message #%d: %s",
           client_id, current_count, buf);

    fflush(stdout);
  }

  if (num_read == -1) {
    perror("read");
  }

  printf("Client %d disconnected.\n", client_id);

  close(cfd);

  return NULL;
}

int main() {
  struct sockaddr_in addr;
  int sfd;

  sfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sfd == -1) {
    handle_error("socket");
  }

  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  addr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(sfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in)) == -1) {
    handle_error("bind");
  }

  if (listen(sfd, LISTEN_BACKLOG) == -1) {
    handle_error("listen");
  }

  printf("Server listening on port %d\n", PORT);
  fflush(stdout);

  for (;;) {
    // TODO: створювати новий потік для кожного нового підключення
    int cfd = accept(sfd, NULL, NULL);

    if (cfd == -1) {
      if (errno == EINTR) {
        continue;
      }
      perror("accept");
      continue;
    }

    struct client_info *client = malloc(sizeof(struct client_info));

    if (client == NULL) {
      perror("malloc");
      close(cfd);
      continue;
    }

    client->cfd = cfd;

    pthread_mutex_lock(&client_id_mutex);
    client->client_id = client_id_counter++;
    pthread_mutex_unlock(&client_id_mutex);

    pthread_t thread;

    // TODO: під час створення потоку вказати handle_client() як функцію потоку
    // та передати їй вказівник на окрему структуру client_info
    int result = pthread_create(
        &thread,
        NULL,
        handle_client,
        client
    );

    if (result != 0) {
      fprintf(stderr, "pthread_create: %s\n", strerror(result));
      close(cfd);
      free(client);
      continue;
    }

    result = pthread_detach(thread);

    if (result != 0) {
      fprintf(stderr, "pthread_detach: %s\n", strerror(result));
    }

    // TODO: видалити виклик sleep()
  }

  close(sfd);

  return 0;
}