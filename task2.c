#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <stdlib.h>

int main() {
    pid_t pid1, pid2;
    struct timespec ts;
    struct tm *time_info;

    printf("Родительский процесс запущен. PID: %d\n", getpid());

    pid1 = fork();

    if (pid1 == 0) {
        clock_gettime(CLOCK_REALTIME, &ts);
        time_info = localtime(&ts.tv_sec);
        printf("Дочерний процесс 1: PID = %d, PPID = %d, Время: %02d:%02d:%02d:%03ld\n",
               getpid(), getppid(),
               time_info->tm_hour, time_info->tm_min, time_info->tm_sec,
               ts.tv_nsec / 1000000);
        exit(0);
    } else if (pid1 > 0) {
        pid2 = fork();

        if (pid2 == 0) {
            clock_gettime(CLOCK_REALTIME, &ts);
            time_info = localtime(&ts.tv_sec);
            printf("Дочерний процесс 2: PID = %d, PPID = %d, Время: %02d:%02d:%02d:%03ld\n",
                   getpid(), getppid(),
                   time_info->tm_hour, time_info->tm_min, time_info->tm_sec,
                   ts.tv_nsec / 1000000);
            exit(0);
        } else if (pid2 > 0) {
            wait(NULL);
            wait(NULL);

            clock_gettime(CLOCK_REALTIME, &ts);
            time_info = localtime(&ts.tv_sec);
            printf("Родительский процесс: PID = %d, Время: %02d:%02d:%02d:%03ld\n",
                   getpid(),
                   time_info->tm_hour, time_info->tm_min, time_info->tm_sec,
                   ts.tv_nsec / 1000000);

            printf("\nВыполняем команду ps -x:\n");
            system("ps -x | grep -E \"PID|$PPID\"");
        } else {
            perror("Ошибка при втором вызове fork");
            return 1;
        }
    } else {
        perror("Ошибка при первом вызове fork");
        return 1;
    }

    return 0;
}