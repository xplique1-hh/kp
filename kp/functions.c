#include <stdio.h>
#include <math.h>
#include "functions.h"

void print_header(void)
{
    printf("Состояние программы: ИНИЦИАЛИЗАЦИЯ\n");
    printf("============================================================\n");
    printf("  Контроль состояния системы освещения (Вариант 27А)\n");
    printf("  Датчик: освещённость, лк\n");
    printf("============================================================\n\n");
    printf("Программа читает показания датчика из файла %s,\n", CONTROL_FILE);
    printf("вычисляет Q и контролирует его отклонение от Q0.\n\n");
}

void print_menu(double q0, double warn, double smax)
{
    printf("\n===== МЕНЮ =====\n");
    printf("Настройки: Q0 = %.2f, порог предупреждения = %.2f, Smax = %.2f\n",
           q0, warn, smax);
    printf("1 - обработать файл\n");
    printf("2 - изменить настройки\n");
    printf("0 - выход\n");
}

int read_choice(void)
{
    int choice = 0;

    printf("Ваш выбор: ");
    scanf_s("%d", &choice);
    return choice;
}

double read_value(void)
{
    double value = 0.0;

    scanf_s("%lf", &value);
    return value;
}

int input_x(double x)
{
    if (!(x >= X_MIN && x <= X_MAX))
    {
        return RC_RANGE;
    }
    return RC_OK;
}

double convert_x_to_q(double x)
{
    if (x < 200.0)
    {
        return 2.0 * x + 20.0;
    }
    if (x < 400.0)
    {
        return 1.2 * x + 180.0;
    }
    return 0.7 * x + 380.0;
}

int check_state(double q, double q0, double warn, double smax)
{
    double dev = fabs(q - q0);

    if (dev > smax)
    {
        return STATE_ALARM;
    }
    if (dev > warn)
    {
        return STATE_WARNING;
    }
    return STATE_NORM;
}

void print_state(double x, double q, double q0, int state, int previous)
{
    const char *names[] = { "НОРМА", "ПРЕДУПРЕЖДЕНИЕ", "ТРЕВОГА" };
    const char *reasons[] = {
        "отклонение не выше порога предупреждения",
        "отклонение выше порога предупреждения, но не выше Smax",
        "отклонение выше Smax"
    };

    printf("X = %.2f   Q = %.2f   отклонение = %.2f   Состояние: %s\n",
           x, q, fabs(q - q0), names[state]);
    if (state != previous)
    {
        printf("   Переход %s -> %s: %s\n", names[previous], names[state], reasons[state]);
    }
}

int process_file(double q0, double warn, double smax)
{
    FILE *fp = NULL;
    char line[LINE_SIZE];
    double x, q;
    int state;
    int previous = STATE_NORM;
    int length = 0;
    int line_number = 0;
    int n = 0;
    int errors = 0;
    int count;

    if (fopen_s(&fp, CONTROL_FILE, "r") != 0)
    {
        printf("Ошибка: не удалось открыть файл %s\n", CONTROL_FILE);
        printf("Состояние программы: завершена (ошибка открытия файла)\n");
        return 1;
    }

    printf("\nСостояние программы: РАБОТА\n");
    printf("Q0 = %.2f, порог предупреждения = %.2f, Smax = %.2f\n", q0, warn, smax);
    printf("------------------------------------------------------------\n");

    while (fgets(line, LINE_SIZE, fp) != NULL)
    {
        line_number++;
        length = 0;
        count = sscanf_s(line, "%lf %n", &x, &length);

        if (count == EOF)
        {
            continue;
        }
        if (count != 1 || line[length] != '\0' || input_x(x) != RC_OK)
        {
            errors++;
            printf("Строка %d: некорректная запись   Состояние: ОШИБКА ВВОДА\n", line_number);
            continue;
        }

        q = convert_x_to_q(x);
        state = check_state(q, q0, warn, smax);
        print_state(x, q, q0, state, previous);
        previous = state;
        n++;
    }

    if (ferror(fp))
    {
        printf("Ошибка при чтении файла %s\n", CONTROL_FILE);
        fclose(fp);
        printf("Состояние программы: завершена (ошибка чтения)\n");
        return 1;
    }

    fclose(fp);

    printf("------------------------------------------------------------\n");
    if (n == 0 && errors == 0)
    {
        printf("Файл пуст: значений нет\n");
    }
    printf("Обработано значений: %d, ошибочных записей: %d\n", n, errors);
    printf("Состояние программы: завершена (успех выполнения)\n");
    return 0;
}
