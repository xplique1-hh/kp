#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "functions.h"

/*
 * Назначение: Выводит строку с текущим состоянием программы.
 * Параметр state: Название состояния (например, "РАБОТА").
 */
void print_program_state(const char *state)
{
    printf("Состояние программы: %s\n", state);
}

/*
 * Назначение: Выводит текст меню и текущие настройки контроля.
 * Параметр settings: Текущие настройки (Q0, порог предупреждения, Smax).
 */
void print_menu(const Settings *settings)
{
    printf("\n===== МЕНЮ =====\n");
    printf("Настройки: Q0 = %.2f, порог предупреждения = %.2f, Smax = %.2f\n",
           settings->q0, settings->warn, settings->smax);
    printf("1 - обработать файл %s\n", CONTROL_FILE);
    printf("2 - изменить настройки\n");
    printf("3 - обработать данные со стандартного ввода\n");
    printf("0 - выход\n");
}

/*
 * Назначение: Читает и отбрасывает остаток строки из стандартного ввода.
 *
 * Нужна после scanf, чтобы лишние символы не попали в следующий ввод.
 */
void clear_input(void)
{
    int c;

    do
    {
        c = getchar();
    } while (c != '\n' && c != EOF);
}

/*
 * Назначение: Проверяет корректность настроек.
 * Параметр settings: Проверяемые настройки.
 * Возвращает: 1, если Q0 > 0 и 0 < порог предупреждения < Smax (числа конечные),
 *         иначе 0.
 */
int settings_valid(const Settings *settings)
{
    return isfinite(settings->q0) && isfinite(settings->smax) &&
           settings->q0 > 0.0 && settings->warn > 0.0 &&
           settings->warn < settings->smax;
}

/*
 * Назначение: Проверяет, что показание X лежит в допустимом диапазоне.
 * Параметр x: Показание датчика, лк.
 * Возвращает: RC_OK, если X_MIN <= x <= X_MAX, иначе RC_RANGE
 *         (значения nan и inf тоже дают RC_RANGE).
 */
RangeCode validate_x(double x)
{
    if (!(x >= X_MIN && x <= X_MAX))
    {
        return RC_RANGE;
    }
    return RC_OK;
}

/*
 * Назначение: Вычисляет индикатор Q по кусочно-заданной функции варианта 27А.
 * Параметр x: Показание датчика, лк (допустимое значение).
 * Возвращает: Значение Q: 2x+20 при x<200; 1.2x+180 при x<400; иначе 0.7x+380.
 */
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

/*
 * Назначение: Определяет состояние процесса по отклонению Q от Q0.
 * Параметр q: Текущее значение Q.
 * Параметр settings: Настройки с Q0 и порогами.
 * Возвращает: STATE_ALARM при отклонении больше Smax, STATE_WARNING при отклонении
 *         больше порога предупреждения, иначе STATE_NORM.
 */
State check_state(double q, const Settings *settings)
{
    double dev = fabs(q - settings->q0);

    if (dev > settings->smax)
    {
        return STATE_ALARM;
    }
    if (dev > settings->warn)
    {
        return STATE_WARNING;
    }
    return STATE_NORM;
}

/*
 * Назначение: Выводит название состояния без перевода строки и без пояснений.
 * Параметр state: Состояние процесса.
 */
void print_state_name(State state)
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

/*
 * Назначение: Выводит результат измерения и, при смене состояния, причину перехода.
 * Параметр x: Показание датчика.
 * Параметр q: Вычисленное значение Q.
 * Параметр settings: Настройки (нужны Q0 и пороги).
 * Параметр state: Текущее состояние.
 * Параметр previous: Состояние после предыдущего измерения.
 */
void print_state(double x, double q, const Settings *settings, State state, State previous)
{
    printf("X = %.2f   Q = %.2f   отклонение = %.2f   Состояние: ",
           x, q, fabs(q - settings->q0));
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

/*
 * Назначение: Читает одну запись (строку) из потока и проверяет её формат.
 * Параметр in: Поток для чтения (файл или stdin).
 * Возвращает: Структура Record: x — прочитанное число, status — результат:
 *         REC_OK    — число прочитано;
 *         REC_BAD   — строка не число, есть лишние символы или строка длиннее
 *                     LINE_SIZE - 1 символов (остаток строки отбрасывается);
 *         REC_EMPTY — пустая строка;
 *         REC_END   — данных больше нет (конец потока или ошибка чтения).
 */
Record read_record(FILE *in)
{
    Record record = { 0.0, REC_OK };
    char line[LINE_SIZE];
    int length = 0;
    int count;
    int c;

    if (fgets(line, LINE_SIZE, in) == NULL)
    {
        record.status = REC_END;
        return record;
    }
    if (strchr(line, '\n') == NULL && !feof(in))
    {
        do
        {
            c = fgetc(in);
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

/*
 * Назначение: Потоково обрабатывает данные: чтение, проверка, расчёт, контроль, вывод.
 *
 * Записи читаются по одной, массивы не используются. Некорректные записи
 * пропускаются с сообщением, пустые строки игнорируются.
 *
 * Параметр in: Поток данных (файл или stdin).
 * Параметр settings: Настройки контроля.
 * Возвращает: 0 при успешной обработке, 1 при ошибке чтения.
 */
int process_stream(FILE *in, const Settings *settings)
{
    Record record;
    double q;
    State state;
    State previous = STATE_NORM;
    int line_number = 0;
    int n = 0;
    int errors = 0;

    printf("\n");
    print_program_state("РАБОТА");
    printf("Q0 = %.2f, порог предупреждения = %.2f, Smax = %.2f\n",
           settings->q0, settings->warn, settings->smax);
    printf("%s\n", SEPARATOR);

    record = read_record(in);
    while (record.status != REC_END)
    {
        line_number++;
        if (record.status == REC_BAD ||
            (record.status == REC_OK && validate_x(record.x) != RC_OK))
        {
            errors++;
            printf("Строка %d: некорректная запись   Состояние: ОШИБКА ВВОДА\n", line_number);
        }
        else if (record.status == REC_OK)
        {
            q = convert_x_to_q(record.x);
            state = check_state(q, settings);
            print_state(record.x, q, settings, state, previous);
            previous = state;
            n++;
        }
        record = read_record(in);
    }

    printf("%s\n", SEPARATOR);
    if (ferror(in))
    {
        printf("Ошибка при чтении данных\n");
        print_program_state("завершена (ошибка чтения)");
        return 1;
    }
    if (n == 0 && errors == 0)
    {
        printf("Данных нет: значений не получено\n");
    }
    printf("Обработано значений: %d, ошибочных записей: %d\n", n, errors);
    print_program_state("завершена (успех выполнения)");
    return 0;
}

/*
 * Назначение: Открывает файл CONTROL_FILE и обрабатывает его через process_stream.
 * Параметр settings: Настройки контроля.
 * Возвращает: 0 при успехе, 1 если файл не открылся или произошла ошибка чтения.
 */
int process_file(const Settings *settings)
{
    FILE *fp;
    int result;

    fp = fopen(CONTROL_FILE, "r");
    if (fp == NULL)
    {
        printf("Ошибка: не удалось открыть файл %s\n", CONTROL_FILE);
        print_program_state("завершена (ошибка открытия файла)");
        return 1;
    }

    result = process_stream(fp, settings);
    fclose(fp);
    return result;
}
