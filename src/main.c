/* Firmware simulation main loop.
 * Usage: monitor <input.csv> <output.csv>
 * Exit:  0 all samples valid, 1 some samples FAULT, 2 cannot run. */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "monitor.h"
#include "sensor_sim.h"

static int same_file(const char *a, const char *b)
{
    struct stat x, y;
    if (strcmp(a, b) == 0)
        return 1;
    if (stat(a, &x) != 0 || stat(b, &y) != 0)
        return 0;
    /* st_ino is 0 on Windows, where only the name check above applies. */
    return x.st_ino != 0 && x.st_ino == y.st_ino && x.st_dev == y.st_dev;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: monitor <input.csv> <output.csv>\n");
        return 2;
    }
    if (same_file(argv[1], argv[2])) {
        fprintf(stderr, "error: output would overwrite the input\n");
        return 2;
    }
    FILE *in = fopen(argv[1], "r");
    if (!in) {
        fprintf(stderr, "error: cannot open input file\n");
        return 2;
    }
    if (sensor_open(in) != 0) {
        fprintf(stderr, "error: input is empty or header is wrong\n");
        fclose(in);
        return 2;
    }

    sample_t s;
    read_result_t r = sensor_read(in, &s);
    if (r == READ_END) {
        fprintf(stderr, "error: no data rows\n");
        fclose(in);
        return 2;
    }
    FILE *out = fopen(argv[2], "w");
    if (!out) {
        fprintf(stderr, "error: cannot open output file\n");
        fclose(in);
        return 2;
    }

    monitor_t mon;
    monitor_init(&mon);
    unsigned total = 0, count[3] = { 0, 0, 0 };

    fprintf(out, "sample_id,timestamp,sensor,value,threshold,status,state,event,reason\n");
    for (; r != READ_END; r = sensor_read(in, &s)) {
        state_t state = STATE_FAULT;
        event_t event = EVT_NONE;
        if (r == READ_OK) {
            state = monitor_classify(s.value, s.threshold);
            event = monitor_update(&mon, s.channel, state);
        }
        total++;
        count[state]++;
        for (int i = 0; i < FIELD_COUNT; i++)
            fprintf(out, "%s,", s.field[i]);
        fprintf(out, "%s,%s,%s\n", state_name(state), event_name(event), s.reason);
        printf("row %2u  %-11s %-11s value=%-4s thr=%-4s -> %-6s %s %s\n",
               total, s.field[0], s.field[2], s.field[3], s.field[4],
               state_name(state), event == EVT_NONE ? "" : event_name(event), s.reason);
    }

    int failed = ferror(in) || ferror(out);
    fclose(in);
    if (fclose(out) != 0 || failed) {
        fprintf(stderr, "error: read or write failed\n");
        return 2;
    }
    printf("SUMMARY total=%u normal=%u alert=%u fault=%u\n",
           total, count[STATE_NORMAL], count[STATE_ALERT], count[STATE_FAULT]);
    return count[STATE_FAULT] ? 1 : 0;
}
