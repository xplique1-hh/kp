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

    print_header();

    while (running)
    {
        print_menu(q0, warn, smax);
        choice = read_choice();

        switch (choice)
        {
        case 1:
            process_file(q0, warn, smax);
            break;
        case 2:
            printf("Введите целевое значение Q0: ");
            q0 = read_value();
            printf("Введите порог предупреждения: ");
            warn = read_value();
            printf("Введите порог тревоги Smax: ");
            smax = read_value();
            break;
        case 0:
            running = 0;
            break;
        }
    }

    printf("Состояние программы: КОНЕЦ (останов)\n");
    return 0;
}
