#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "sensor_sim.h"

#define HEADER "sample_id,timestamp,sensor,value,threshold,status"

/* Reads one line. Returns 0 at end of file, -1 if too long, 1 if fine. */
static int read_line(FILE *f, char *buf)
{
    if (!fgets(buf, LINE_MAX_LEN, f))
        return 0;
    size_t len = strlen(buf);
    if (len == LINE_MAX_LEN - 1 && buf[len - 1] != '\n') {
        int c;
        while ((c = fgetc(f)) != '\n' && c != EOF) { }
        return -1;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

int sensor_open(FILE *f)
{
    char buf[LINE_MAX_LEN];
    if (read_line(f, buf) != 1)
        return -1;
    const char *p = buf;
    if (strncmp(p, "\xEF\xBB\xBF", 3) == 0)   /* UTF-8 BOM added by Excel */
        p += 3;
    return strcmp(p, HEADER) == 0 ? 0 : -1;
}

static int parse_int(const char *text, int *out)
{
    char *end;
    if (!isdigit((unsigned char)text[0]) && text[0] != '-')
        return -1;
    long v = strtol(text, &end, 10);
    if (*end != '\0' || end == text || v < -1000000L || v > 1000000L)
        return -1;
    *out = (int)v;
    return 0;
}

/* Checks the shape YYYY-MM-DDTHH:MM:SSZ (not calendar validity). */
static int timestamp_ok(const char *t)
{
    const char *shape = "dddd-dd-ddTdd:dd:ddZ";
    if (strlen(t) != strlen(shape))
        return 0;
    for (size_t i = 0; shape[i]; i++) {
        if (shape[i] == 'd' ? !isdigit((unsigned char)t[i]) : t[i] != shape[i])
            return 0;
    }
    return 1;
}

static read_result_t invalid(sample_t *s, const char *reason)
{
    s->reason = reason;
    return READ_INVALID;
}

read_result_t sensor_read(FILE *f, sample_t *s)
{
    for (int i = 0; i < FIELD_COUNT; i++)
        s->field[i] = "";
    s->reason = "";

    int r = read_line(f, s->line);
    if (r == 0)
        return READ_END;
    if (r < 0)
        return invalid(s, "line too long");

    /* Split by hand: strtok() would silently skip empty fields. */
    int n = 0;
    char *p = s->line;
    for (;;) {
        char *comma = strchr(p, ',');
        if (comma)
            *comma = '\0';
        if (n < FIELD_COUNT)
            s->field[n] = p;
        n++;
        if (!comma)
            break;
        p = comma + 1;
    }
    if (n != FIELD_COUNT)
        return invalid(s, "wrong number of fields");

    for (int i = 0; i < FIELD_COUNT; i++)
        if (s->field[i][0] == '\0')
            return invalid(s, "missing field");

    if (!timestamp_ok(s->field[1]))
        return invalid(s, "bad timestamp");

    if      (strcmp(s->field[2], "voltage") == 0)     s->channel = CH_VOLTAGE;
    else if (strcmp(s->field[2], "current") == 0)     s->channel = CH_CURRENT;
    else if (strcmp(s->field[2], "temperature") == 0) s->channel = CH_TEMPERATURE;
    else return invalid(s, "unknown sensor");

    if (parse_int(s->field[3], &s->value) != 0)
        return invalid(s, "value is not an integer");
    if (parse_int(s->field[4], &s->threshold) != 0)
        return invalid(s, "threshold is not an integer");
    if (s->value < VALUE_MIN || s->value > VALUE_MAX)
        return invalid(s, "value out of range");
    if (s->threshold < VALUE_MIN || s->threshold > VALUE_MAX)
        return invalid(s, "threshold out of range");

    if (strcmp(s->field[5], "open") && strcmp(s->field[5], "pending") &&
        strcmp(s->field[5], "closed"))
        return invalid(s, "unknown status");

    return READ_OK;
}
