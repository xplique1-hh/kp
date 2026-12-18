#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "functions.h"

/*
 * Назначение: Точка входа: выводит заголовок и запускает меню.
 *
 * Пункты меню: 1 — обработать control.txt, 2 — изменить настройки,
 * 3 — обработать данные со стандартного ввода, 0 — выход.
 *
 * Возвращает: 0 при нормальном завершении.
 */
int main(void)
{
    Settings settings = { 500.0, 700.0, 1000.0 };
    Settings new_settings;
    int choice;
    int read_ok;
    int running = 1;

    setlocale(LC_CTYPE, "RUS");

    print_program_state("ИНИЦИАЛИЗАЦИЯ");
    printf("Контроль состояния системы освещения (Вариант 27А).\n");
    printf("Программа читает показания датчика освещённости из файла %s,\n", CONTROL_FILE);
    printf("вычисляет Q и контролирует его отклонение от Q0.\n");

    while (running)
    {
        print_menu(&settings);
        printf("Ваш выбор: ");
        read_ok = scanf("%d", &choice);
        clear_input();
        if (read_ok != 1)
        {
            choice = (read_ok == EOF) ? 0 : -1;
        }

        switch (choice)
        {
        case 1:
            process_file(&settings);
            break;
        case 2:
            new_settings = settings;
            printf("Введите Q0, порог предупреждения и Smax через пробел: ");
            read_ok = scanf("%lf %lf %lf", &new_settings.q0, &new_settings.warn, &new_settings.smax);
            clear_input();
            if (read_ok == 3 && settings_valid(&new_settings))
            {
                settings = new_settings;
                printf("Настройки изменены\n");
            }
            else
            {
                printf("Настройки не изменены: нужны числа, Q0 > 0 и 0 < порог предупреждения < Smax\n");
            }
            break;
        case 3:
            printf("Вводите значения по одному в строке. Конец ввода: Ctrl+Z и Enter (Windows) или Ctrl+D.\n");
            process_stream(stdin, &settings);
            clearerr(stdin);
            break;
        case 0:
            running = 0;
            break;
        default:
            printf("Неверный пункт меню\n");
            break;
        }
    }

    print_program_state("КОНЕЦ (останов)");
    return 0;
}
