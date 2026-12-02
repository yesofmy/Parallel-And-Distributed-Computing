#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    pid_t pid;
    int num;
    int status;

    printf("Before fork: PID = %ld, PPID = %ld\n",
           (long)getpid(), (long)getppid());
    fflush(stdout);

    pid = fork();

    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        printf("Child: PID = %ld, PPID = %ld, fork() = %ld\n",
               (long)getpid(), (long)getppid(), (long)pid);

        for (num = 0; num < 6; num++) {
            printf("Child: num = %d\n", num);
            fflush(stdout);
            sleep(1);
        }
    } else {
        printf("Parent: PID = %ld, PPID = %ld, fork() = %ld\n",
               (long)getpid(), (long)getppid(), (long)pid);

        for (num = 0; num < 6; num += 2) {
            printf("Parent: num = %d\n", num);
            fflush(stdout);
            sleep(1);
        }

        printf("Parent: waiting for child\n");
        fflush(stdout);

        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            return EXIT_FAILURE;
        }

        printf("Parent: child has finished\n");
    }

    return EXIT_SUCCESS;
}