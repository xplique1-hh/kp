#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stdio.h>

#define CONTROL_FILE "control.txt"
#define LINE_SIZE    256

#define X_MIN 0.0
#define X_MAX 100000.0

#define RC_OK    0
#define RC_RANGE 1

#define REC_OK    0
#define REC_BAD   1
#define REC_EMPTY 2
#define REC_END   -1

#define STATE_NORM    0
#define STATE_WARNING 1
#define STATE_ALARM   2

typedef struct
{
    double x;
    int status;
} Record;

void print_menu(double q0, double warn, double smax);
int validate_x(double x);
double convert_x_to_q(double x);
int check_state(double q, double q0, double warn, double smax);
void print_state_name(int state);
void print_state(double x, double q, double q0, int state, int previous);
Record read_record(FILE *file);
int process_file(double q0, double warn, double smax);

#endif
