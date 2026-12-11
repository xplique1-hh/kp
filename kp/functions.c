#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "functions.h"

void print_menu(double q0, double warn, double smax)
{
    printf("\n===== МЕНЮ =====\n");
    printf("Настройки: Q0 = %.2f, порог предупреждения = %.2f, Smax = %.2f\n",
           q0, warn, smax);
    printf("1 - обработать файл\n");
    printf("2 - изменить настройки\n");
    printf("0 - выход\n");
}

int validate_x(double x)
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

void print_state_name(int state)
{
    if (state == STATE_NORM)
    {
        printf("НОРМА");
    }
    else if (state == STATE_WARNING)
    {
        printf("ПРЕДУПРЕЖДЕНИЕ");
    }
    else
    {
        printf("ТРЕВОГА");
    }
}

void print_state(double x, double q, double q0, int state, int previous)
{
    printf("X = %.2f   Q = %.2f   отклонение = %.2f   Состояние: ",
           x, q, fabs(q - q0));
    print_state_name(state);
    printf("\n");

    if (state != previous)
    {
        printf("   Переход ");
        print_state_name(previous);
        printf(" -> ");
        print_state_name(state);
        printf(": ");
        if (state == STATE_ALARM)
        {
            printf("отклонение выше Smax\n");
        }
        else if (state == STATE_WARNING)
        {
            printf("отклонение выше порога предупреждения, но не выше Smax\n");
        }
        else
        {
            printf("отклонение не выше порога предупреждения\n");
        }
    }
}

Record read_record(FILE *file)
{
    Record record = { 0.0, REC_OK };
    char line[LINE_SIZE];
    int length = 0;
    int count;
    int c;

    if (fgets(line, LINE_SIZE, file) == NULL)
    {
        record.status = REC_END;
        return record;
    }
    if (strchr(line, '\n') == NULL && !feof(file))
    {
        do
        {
            c = fgetc(file);
        } while (c != '\n' && c != EOF);
        record.status = REC_BAD;
        return record;
    }

    count = sscanf(line, "%lf %n", &record.x, &length);
    if (count == EOF)
    {
        record.status = REC_EMPTY;
    }
    else if (count != 1 || line[length] != '\0')
    {
        record.status = REC_BAD;
    }
    return record;
}

int process_file(double q0, double warn, double smax)
{
    FILE *fp;
    Record record;
    double q;
    int state;
    int previous = STATE_NORM;
    int line_number = 0;
    int n = 0;
    int errors = 0;

    fp = fopen(CONTROL_FILE, "r");
    if (fp == NULL)
    {
        printf("Ошибка: не удалось открыть файл %s\n", CONTROL_FILE);
        printf("Состояние программы: завершена (ошибка открытия файла)\n");
        return 1;
    }

    printf("\nСостояние программы: РАБОТА\n");
    printf("Q0 = %.2f, порог предупреждения = %.2f, Smax = %.2f\n", q0, warn, smax);
    printf("------------------------------------------------------------\n");

    record = read_record(fp);
    while (record.status != REC_END)
    {
        line_number++;
        if (record.status == REC_BAD || (record.status == REC_OK && validate_x(record.x) != RC_OK))
        {
            errors++;
            printf("Строка %d: некорректная запись   Состояние: ОШИБКА ВВОДА\n", line_number);
        }
        else if (record.status == REC_OK)
        {
            q = convert_x_to_q(record.x);
            state = check_state(q, q0, warn, smax);
            print_state(record.x, q, q0, state, previous);
            previous = state;
            n++;
        }
        record = read_record(fp);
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
