#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int value = 10;
    pid_t pid;
    int status;

    pid = fork();

    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        printf("Child (PID = %ld): initial value = %d\n",
               (long)getpid(), value);

        value += 100;

        printf("Child (PID = %ld): new value = %d\n",
               (long)getpid(), value);
        fflush(stdout);

        return EXIT_SUCCESS;
    } else {
        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            return EXIT_FAILURE;
        }

        printf("Parent (PID = %ld): value after child finished = %d\n",
               (long)getpid(), value);

        value += 1;

        printf("Parent (PID = %ld): new value = %d\n",
               (long)getpid(), value);

        if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
            fprintf(stderr, "Child process did not exit successfully\n");
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}