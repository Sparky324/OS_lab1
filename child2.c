#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#define BUFFER_SIZE 1024

void invert_string(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - i - 1];
        str[len - i - 1] = temp;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <имя_файла>\n", argv[0]);
        return 1;
    }

    char *filename = argv[1];
    char buffer[BUFFER_SIZE];
    
    FILE *file = fopen(filename, "a");
    if (file == NULL) {
        fprintf(stderr, "Child2: Ошибка открытия файла '%s': %s\n", filename, strerror(errno));
        perror("Child2: fopen failed");
        return 1;
    }
    
    printf("Child2: Файл '%s' успешно открыт\n", filename);
    fprintf(file, "=== Child2 started ===\n");
    fflush(file);

    printf("Child2: Ожидание ввода из pipe...\n");
    
    int line_count = 0;
    while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        line_count++;
        buffer[strcspn(buffer, "\n")] = '\0';

        char inverted[BUFFER_SIZE];
        strcpy(inverted, buffer);
        invert_string(inverted);

        printf("Child2[%d]: исходная='%s', инвертированная='%s'\n", line_count, buffer, inverted);
        fflush(stdout);
        
        fprintf(file, "Child2[%d]: исходная='%s', инвертированная='%s'\n", line_count, buffer, inverted);
        fflush(file);
        
        printf("Child2: Данные записаны в файл\n");
    }

    fclose(file);
    
    return 0;
}