/* Simulated sensor driver: each read returns the next row of a CSV file. */
#ifndef SENSOR_SIM_H
#define SENSOR_SIM_H

#include <stdio.h>
#include "monitor.h"

#define LINE_MAX_LEN 256
#define FIELD_COUNT  6

typedef enum { READ_OK, READ_INVALID, READ_END } read_result_t;

typedef struct {
    char        line[LINE_MAX_LEN];
    const char *field[FIELD_COUNT];   /* original text, "" if absent */
    channel_t   channel;
    int         value;
    int         threshold;
    const char *reason;               /* set when READ_INVALID */
} sample_t;

/* Returns 0 if the first line is the expected header. */
int           sensor_open(FILE *f);
read_result_t sensor_read(FILE *f, sample_t *s);

#endif
