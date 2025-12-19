#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>

#define MAX_PATH 256

int main() {
    char dir1[MAX_PATH], dir2[MAX_PATH];
    int max_processes;

    printf("Введите путь к Dir1: ");
    scanf("%s", dir1);
    printf("Введите путь к Dir2: ");
    scanf("%s", dir2);
    printf("Введите максимальное количество процессов: ");
    scanf("%d", &max_processes);

    DIR *d1 = opendir(dir1);
    if (!d1) {
        perror("Ошибка открытия Dir1");
        return 1;
    }

    // Создаём Dir2 если нет
    mkdir(dir2, 0755);

    struct dirent *entry;
    int active_processes = 0;

    while ((entry = readdir(d1)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        char file1[MAX_PATH], file2[MAX_PATH];
        snprintf(file1, MAX_PATH, "%s/%s", dir1, entry->d_name);
        snprintf(file2, MAX_PATH, "%s/%s", dir2, entry->d_name);

        // Проверяем, есть ли файл в Dir2
        if (access(file2, F_OK) == 0)
            continue;

        // Ждём, если достигли максимума процессов
        while (active_processes >= max_processes) {
            waitpid(-1, NULL, WNOHANG);
            active_processes--;
            sleep(1);
        }

        pid_t pid = fork();

        if (pid == 0) {
            // Дочерний процесс - копируем файл
            FILE *src = fopen(file1, "rb");
            FILE *dst = fopen(file2, "wb");

            if (!src || !dst) {
                perror("Ошибка открытия файла");
                exit(1);
            }

            char buffer[1024];
            size_t bytes, total = 0;

            while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
                fwrite(buffer, 1, bytes, dst);
                total += bytes;
            }

            fclose(src);
            fclose(dst);

            // Копируем права доступа
            struct stat st;
            stat(file1, &st);
            chmod(file2, st.st_mode);

            printf("Процесс %d: Файл '%s' скопирован (%ld байт)\n",
                   getpid(), entry->d_name, total);
            exit(0);
        }
        else if (pid > 0) {
            active_processes++;
        }
        else {
            perror("Ошибка fork");
        }
    }

    // Ждём завершения всех процессов
    while (active_processes > 0) {
        wait(NULL);
        active_processes--;
    }

    closedir(d1);
    return 0;
}