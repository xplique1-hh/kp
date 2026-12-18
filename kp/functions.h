#ifndef FUNCTIONS_H
#define FUNCTIONS_H

/*
 * Файл: functions.h
 * Назначение: Объявления функций, типов и констант программы контроля освещения
 *        (вариант 27А).
 */

#include <stdio.h>

#define CONTROL_FILE "control.txt"
#define LINE_SIZE    256
#define SEPARATOR    "------------------------------------------------------------"

#define X_MIN 0.0
#define X_MAX 100000.0

/*
 */
typedef enum { STATE_NORM, STATE_WARNING, STATE_ALARM } State;

/*
 */
typedef enum { RC_OK, RC_RANGE } RangeCode;

/*
 */
typedef enum { REC_OK, REC_BAD, REC_EMPTY, REC_END } RecordStatus;

/*
 */
typedef struct
{
    double q0;
    double warn;
    double smax;
} Settings;

/*
 */
typedef struct
{
    double x;
    RecordStatus status;
} Record;

/*
 */
void print_program_state(const char *state);

/*
 */
void print_menu(const Settings *settings);

/*
 */
void clear_input(void);

/*
 */
int settings_valid(const Settings *settings);

/*
 */
RangeCode validate_x(double x);

/*
 */
double convert_x_to_q(double x);

/*
 */
State check_state(double q, const Settings *settings);

/*
 */
void print_state_name(State state);

/*
 */
void print_state(double x, double q, const Settings *settings, State state, State previous);

/*
 */
Record read_record(FILE *in);

/*
 */
int process_stream(FILE *in, const Settings *settings);

/*
 */
int process_file(const Settings *settings);

#endif
