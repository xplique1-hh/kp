#ifndef FUNCTIONS_H
#define FUNCTIONS_H

/*
 * Файл: functions.h
 * Назначение: объявления функций, типов и констант программы контроля
 *             состояния системы освещения (вариант 27А).
 */

/* Нужен компилятору Visual Studio; заголовок подключается первым в каждом .c-файле. */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>

#define CONTROL_FILE "control.txt"
#define SEPARATOR    "------------------------------------------------------------"

#define X_MIN       0.0
#define X_MAX       100000.0
#define SETTING_MAX 1e9

/* Состояние процесса по результату контроля. */
typedef enum { STATE_NORM, STATE_WARNING, STATE_ALARM } State;

/* Результат проверки диапазона X. */
typedef enum { RC_OK, RC_RANGE } RangeCode;

/* Результат чтения одной записи: число прочитано, запись некорректна, данных больше нет. */
typedef enum { REC_OK, REC_BAD, REC_END } RecordStatus;

/* Настройки контроля: целевое значение и пороги. */
typedef struct
{
    double q0;
    double warn;
    double smax;
} Settings;

/* Одна прочитанная запись: значение X и код результата чтения. */
typedef struct
{
    double x;
    RecordStatus status;
} Record;

/* Выводит строку «Состояние программы: ...» в едином формате. */
void print_program_state(const char *state);

/* Выводит меню и текущие настройки. */
void print_menu(const Settings *settings);

/* Читает и отбрасывает остаток текущей строки ввода. */
void clear_input(void);

/* Проверяет корректность настроек: возвращает 1 или 0. */
int settings_valid(const Settings *settings);

/* Проверяет, что X лежит в допустимом диапазоне. */
RangeCode validate_x(double x);

/* Вычисляет индикатор Q по показанию X. */
double convert_x_to_q(double x);

/* Определяет состояние процесса по отклонению Q от Q0. */
State check_state(double q, const Settings *settings);

/* Возвращает название состояния в виде строки. */
const char *state_name(State state);

/* Выводит результат измерения и причину смены состояния. */
void print_state(double x, double q, const Settings *settings, State state, State previous);

/* Читает одну запись (число в строке) из потока. */
Record read_record(FILE *in);

/* Обрабатывает данные из потока (файл или stdin). */
int process_stream(FILE *in, const Settings *settings);

/* Открывает файл control.txt и обрабатывает его. */
int process_file(const Settings *settings);

#endif
