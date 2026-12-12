#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "proclaunch.h"

#ifdef _WIN32
#include <windows.h>
void sleep_ms(int ms) { Sleep(ms); }
#else
#include <unistd.h>
void sleep_ms(int ms) { usleep(ms * 1000); }
#endif

int main(int argc, char **argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    if (argc >= 4 && strcmp(argv[1], "--child") == 0)
    {
        int code = atoi(argv[2]);
        int delay = atoi(argv[3]);
        sleep_ms(delay);
        return code;
    }

    printf("Тест 1: Фоновый запуск (1 сек, код 42)...\n");
    const char *args[] = {argv[0], "--child", "42", "1000", NULL};
    pl_process proc;
    if (pl_start(args, &proc) != 0)
    {
        printf("[FAIL] Не удалось запустить\n");
        return 1;
    }

    int iterations = 0;
    int code = 0;
    while (pl_poll(&proc, &code) == 0)
    {
        iterations++;
        sleep_ms(100);
    }
    if (iterations > 3 && code == 42)
        printf("[ OK ] Тест 1 пройден\n");
    else
        printf("[FAIL] Тест 1 (iter=%d, code=%d)\n", iterations, code);

    printf("Тест 2: Запуск несуществующей программы...\n");
    const char *bad_args[] = {"no_such_program_12345", NULL};
    if (pl_start(bad_args, &proc) == -1)
    {
        printf("[ OK ] Тест 2 пройден\n");
    }
    else
    {
        printf("[FAIL] Тест 2 (программа якобы запустилась)\n");
        pl_wait(&proc, &code);
    }

    return 0;
}