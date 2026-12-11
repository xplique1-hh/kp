#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "functions.h"

int main(void)
{
    double q0 = 500.0;
    double warn = 700.0;
    double smax = 1000.0;
    int choice;
    int running = 1;

    setlocale(LC_CTYPE, "RUS");

    printf("Состояние программы: ИНИЦИАЛИЗАЦИЯ\n");
    printf("Контроль состояния системы освещения (Вариант 27А).\n");
    printf("Программа читает показания датчика освещённости из файла %s,\n", CONTROL_FILE);
    printf("вычисляет Q и контролирует его отклонение от Q0.\n");

    while (running)
    {
        print_menu(q0, warn, smax);
        printf("Ваш выбор: ");
        choice = 0;
        scanf("%d", &choice);

        switch (choice)
        {
        case 1:
            process_file(q0, warn, smax);
            break;
        case 2:
            printf("Введите целевое значение Q0: ");
            scanf("%lf", &q0);
            printf("Введите порог предупреждения: ");
            scanf("%lf", &warn);
            printf("Введите порог тревоги Smax: ");
            scanf("%lf", &smax);
            break;
        case 0:
            running = 0;
            break;
        }
    }

    printf("Состояние программы: КОНЕЦ (останов)\n");
    return 0;
}
