#include "functions.h"
#include <math.h>

/*
 * Назначение: выводит строку с текущим состоянием программы.
 *             Функция нужна ради единого формата: состояние программы
 *             выводится в пяти местах и должно выглядеть одинаково.
 * Параметр state: название состояния (например, "РАБОТА").
 */
void print_program_state(const char *state)
{
    printf("Состояние программы: %s\n", state);
}

/*
 * Назначение: выводит текст меню и текущие настройки контроля.
 * Параметр settings: текущие настройки (Q0, порог предупреждения, Smax).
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
 * Назначение: читает и отбрасывает остаток строки из стандартного ввода.
 *             Нужна после scanf, чтобы лишние символы не попали в следующий ввод.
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
 * Назначение: проверяет корректность настроек.
 * Параметр settings: проверяемые настройки.
 * Возвращает: 1, если 0 < Q0 < SETTING_MAX, 0 < порог предупреждения < Smax
 *             и Smax < SETTING_MAX; иначе 0. Значения nan и inf не проходят
 *             проверку, так как сравнения с ними ложны.
 */
int settings_valid(const Settings *settings)
{
    return settings->q0 > 0.0 && settings->q0 < SETTING_MAX &&
           settings->warn > 0.0 && settings->warn < settings->smax &&
           settings->smax < SETTING_MAX;
}

/*
 * Назначение: проверяет, что показание X лежит в допустимом диапазоне.
 * Параметр x: показание датчика, лк.
 * Возвращает: RC_OK, если X_MIN <= x <= X_MAX, иначе RC_RANGE
 *             (значения nan и inf тоже дают RC_RANGE).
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
 * Назначение: вычисляет индикатор Q по кусочно-заданной функции варианта 27А.
 * Параметр x: показание датчика, лк (допустимое значение).
 * Возвращает: Q = 2x+20 при x<200; 1.2x+180 при x<400; иначе 0.7x+380.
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
 * Назначение: определяет состояние процесса по отклонению Q от Q0.
 * Параметр q: текущее значение Q.
 * Параметр settings: настройки с Q0 и порогами.
 * Возвращает: STATE_ALARM при отклонении больше Smax, STATE_WARNING при
 *             отклонении больше порога предупреждения, иначе STATE_NORM.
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
 * Назначение: возвращает название состояния для вывода на экран.
 * Параметр state: состояние процесса.
 * Возвращает: строку "НОРМА", "ПРЕДУПРЕЖДЕНИЕ" или "ТРЕВОГА".
 */
const char *state_name(State state)
{
    if (state == STATE_NORM)
    {
        return "НОРМА";
    }
    if (state == STATE_WARNING)
    {
        return "ПРЕДУПРЕЖДЕНИЕ";
    }
    return "ТРЕВОГА";
}

/*
 * Назначение: выводит результат измерения и, при смене состояния,
 *             причину перехода.
 * Параметр x: показание датчика.
 * Параметр q: вычисленное значение Q.
 * Параметр settings: настройки (нужны Q0 и пороги).
 * Параметр state: текущее состояние.
 * Параметр previous: состояние после предыдущего измерения.
 */
void print_state(double x, double q, const Settings *settings, State state, State previous)
{
    printf("X = %.2f   Q = %.2f   отклонение = %.2f   Состояние: %s\n",
           x, q, fabs(q - settings->q0), state_name(state));

    if (state != previous)
    {
        printf("   Переход %s -> %s: ", state_name(previous), state_name(state));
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
 * Назначение: читает одну запись (число в строке) из потока.
 *             Пустые строки пропускаются. Если запись некорректна, остаток
 *             строки отбрасывается, чтобы следующий вызов начал с новой строки.
 * Параметр in: поток для чтения (файл или stdin).
 * Возвращает: структуру Record: x - прочитанное число, status - результат:
 *             REC_OK  - число прочитано, в строке больше ничего нет;
 *             REC_BAD - в строке не число или после числа есть лишние символы;
 *             REC_END - данных больше нет (конец потока или ошибка чтения).
 */
Record read_record(FILE *in)
{
    Record record = { 0.0, REC_OK };
    char ch = ' ';
    int count;

    count = fscanf(in, "%lf", &record.x);
    if (count == EOF)
    {
        record.status = REC_END;
        return record;
    }
    if (count != 1)
    {
        record.status = REC_BAD;
    }

    count = fscanf(in, "%c", &ch);
    while (count == 1 && (ch == ' ' || ch == '\t' || ch == '\r'))
    {
        count = fscanf(in, "%c", &ch);
    }
    if (count == 1 && ch != '\n')
    {
        record.status = REC_BAD;
    }
    while (count == 1 && ch != '\n')
    {
        count = fscanf(in, "%c", &ch);
    }
    return record;
}

/*
 * Назначение: потоково обрабатывает данные: чтение, проверка, расчёт,
 *             контроль, вывод. Записи читаются по одной, массивы не
 *             используются. Некорректные записи пропускаются с сообщением.
 * Параметр in: поток данных (файл или stdin).
 * Параметр settings: настройки контроля.
 * Возвращает: 0 при успешной обработке, 1 при ошибке чтения.
 */
int process_stream(FILE *in, const Settings *settings)
{
    Record record;
    double q;
    State state;
    State previous = STATE_NORM;
    int record_number = 0;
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
        record_number++;
        if (record.status == REC_OK && validate_x(record.x) == RC_OK)
        {
            q = convert_x_to_q(record.x);
            state = check_state(q, settings);
            print_state(record.x, q, settings, state, previous);
            previous = state;
            n++;
        }
        else
        {
            errors++;
            printf("Запись %d: некорректная   Состояние: ОШИБКА ВВОДА\n", record_number);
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
 * Назначение: открывает файл CONTROL_FILE и обрабатывает его через process_stream.
 * Параметр settings: настройки контроля.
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
