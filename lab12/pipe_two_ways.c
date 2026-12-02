#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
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

        Vector received;

        ssize_t bytes_read = read(
            pipe_parent_child[0],
            &received,
            sizeof(received)
        );

        if (bytes_read != (ssize_t)sizeof(received)) {
            perror("Child read");
            close(pipe_parent_child[0]);
            close(pipe_child_parent[1]);
            return EXIT_FAILURE;
        }

        printf("Child: received vector (%.2f, %.2f, %.2f)\n",
               received.x, received.y, received.z);

        double length = sqrt(
            received.x * received.x +
            received.y * received.y +
            received.z * received.z
        );

        printf("Child: calculated vector length = %.4f\n", length);

        ssize_t bytes_written = write(
            pipe_child_parent[1],
            &length,
            sizeof(length)
        );

        close(pipe_parent_child[0]);
        close(pipe_child_parent[1]);

        if (bytes_written != (ssize_t)sizeof(length)) {
            perror("Child write");
            return EXIT_FAILURE;
        }

        return EXIT_SUCCESS;
    }

    close(pipe_parent_child[0]);
    close(pipe_child_parent[1]);

    Vector vector = {43.0, 1.0, 8.0};

    printf("Parent: sending vector (%.2f, %.2f, %.2f)\n",
           vector.x, vector.y, vector.z);

    ssize_t bytes_written = write(
        pipe_parent_child[1],
        &vector,
        sizeof(vector)
    );

    close(pipe_parent_child[1]);

    if (bytes_written != (ssize_t)sizeof(vector)) {
        perror("Parent write");
        close(pipe_child_parent[0]);
        waitpid(pid, NULL, 0);
        return EXIT_FAILURE;
    }

    double received_length;

    ssize_t bytes_read = read(
        pipe_child_parent[0],
        &received_length,
        sizeof(received_length)
    );

    close(pipe_child_parent[0]);

    if (bytes_read != (ssize_t)sizeof(received_length)) {
        perror("Parent read");
        waitpid(pid, NULL, 0);
        return EXIT_FAILURE;
    }

    printf("Parent: received vector length = %.4f\n",
           received_length);

    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
