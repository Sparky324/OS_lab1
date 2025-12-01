#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

#define BUFFER_SIZE 1024

int pipe1[2], pipe2[2];

void signal_handler(int sig) {
    printf("\nПолучен сигнал завершения. Корректное завершение...\n");
    close(pipe1[1]);
    close(pipe2[1]);
    exit(0);
}

int main() {
    pid_t pid1, pid2;
    char filename1[256], filename2[256];
    
    signal(SIGINT, signal_handler);
    
    printf("Введите имя файла для child1: ");
    if (fgets(filename1, sizeof(filename1), stdin) == NULL) {
        perror("Ошибка чтения имени файла");
        exit(1);
    }
    filename1[strcspn(filename1, "\n")] = '\0';
    
    printf("Введите имя файла для child2: ");
    if (fgets(filename2, sizeof(filename2), stdin) == NULL) {
        perror("Ошибка чтения имени файла");
        exit(1);
    }
    filename2[strcspn(filename2, "\n")] = '\0';
    
    if (pipe(pipe1) == -1 || pipe(pipe2) == -1) {
        perror("Ошибка создания pipe");
        exit(1);
    }
    
    pid1 = fork();
    if (pid1 == -1) {
        perror("Ошибка fork");
        exit(1);
    }
    
    if (pid1 == 0) {
        close(pipe1[1]);
        dup2(pipe1[0], STDIN_FILENO);
        close(pipe1[0]);
        
        execl("./child1", "child1", filename1, NULL);
        perror("Ошибка execl child1");
        exit(1);
    }
    
    pid2 = fork();
    if (pid2 == -1) {
        perror("Ошибка fork");
        exit(1);
    }
    
    if (pid2 == 0) {
        close(pipe2[1]);
        dup2(pipe2[0], STDIN_FILENO);
        close(pipe2[0]);
        
        execl("./child2", "child2", filename2, NULL);
        perror("Ошибка execl child2");
        exit(1);
    }
    
    close(pipe1[0]);
    close(pipe2[0]);
    
    printf("Родительский процесс запущен. Введите строки (Ctrl+D для завершения):\n");
    
    char buffer[BUFFER_SIZE];
    int empty_input_count = 0;
    
    while (1) {
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            if (feof(stdin)) {
                printf("\nПолучен EOF. Завершение ввода...\n");
                break;
            } else {
                perror("Ошибка чтения ввода");
                break;
            }
        }
        
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len-1] == '\n') {
            buffer[len-1] = '\0';
            len--;
        }
        
        if (len == 0) {
            empty_input_count++;
            if (empty_input_count >= 2) {
                printf("Пустой ввод. Завершение...\n");
                break;
            }
            continue;
        } else {
            empty_input_count = 0;
        }
        
        if (strcmp(buffer, "exit") == 0 || strcmp(buffer, "quit") == 0) {
            printf("Завершение работы...\n");
            break;
        }
        
        if (len > 10) {
            strcat(buffer, "\n");
            if (write(pipe2[1], buffer, strlen(buffer)) == -1) {
                perror("Ошибка записи в pipe2");
            }
        } else {
            strcat(buffer, "\n");
            if (write(pipe1[1], buffer, strlen(buffer)) == -1) {
                perror("Ошибка записи в pipe1");
            }
        }
    }
    
    close(pipe1[1]);
    close(pipe2[1]);
    
    int status1, status2;
    waitpid(pid1, &status1, 0);
    waitpid(pid2, &status2, 0);
    
    return 0;
}