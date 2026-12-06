#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    pid_t pid = fork();
    if (pid == 0) {
        printf("Child PID %d finished\n", getpid());
        exit(0);
    } else {
        printf("Parent PID %d, child PID %d\n", getpid(), pid);
        printf("Child is now zombie. Sleeping 30 seconds...\n");
        sleep(30);
        waitpid(pid, NULL, 0);
        printf("Zombie reaped.\n");
    }
    return 0;
}