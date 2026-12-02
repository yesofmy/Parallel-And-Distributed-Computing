#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <math.h>

typedef struct {
    double x;
    double y;
    double z;
} Vector;

int main(void) {
    int pipe_parent_child[2];
    int pipe_child_parent[2];

    if (pipe(pipe_parent_child) == -1 ||
        pipe(pipe_child_parent) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        close(pipe_parent_child[1]);
        close(pipe_child_parent[0]);

        printf("Child PID: %d\n", getpid());
        fflush(stdout);

        Vector received;

        printf("Child: waiting for vector...\n");
        fflush(stdout);

        ssize_t bytes_read = read(
            pipe_parent_child[0],
            &received,
            sizeof(received)
        );

        if (bytes_read != (ssize_t)sizeof(received)) {
            perror("Child read");
            return EXIT_FAILURE;
        }

        double length = sqrt(
            received.x * received.x +
            received.y * received.y +
            received.z * received.z
        );

        write(pipe_child_parent[1], &length, sizeof(length));

        close(pipe_parent_child[0]);
        close(pipe_child_parent[1]);

        return EXIT_SUCCESS;
    }

    close(pipe_parent_child[0]);
    close(pipe_child_parent[1]);

    printf("Parent PID: %d\n", getpid());
    fflush(stdout);

    double received_length;

    printf("Parent: waiting for result...\n");
    fflush(stdout);

    ssize_t bytes_read = read(
        pipe_child_parent[0],
        &received_length,
        sizeof(received_length)
    );

    if (bytes_read != (ssize_t)sizeof(received_length)) {
        perror("Parent read");
        return EXIT_FAILURE;
    }

    Vector vector = {43.0, 1.0, 8.0};

    write(pipe_parent_child[1], &vector, sizeof(vector));

    close(pipe_parent_child[1]);
    close(pipe_child_parent[0]);

    return EXIT_SUCCESS;
}
