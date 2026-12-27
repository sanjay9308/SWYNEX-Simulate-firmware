/* Threshold state logic. No file I/O here, so it could move to a real MCU. */
#ifndef MONITOR_H
#define MONITOR_H

#define VALUE_MIN 0     /* assumed valid range for value and threshold */
#define VALUE_MAX 100

typedef enum { CH_VOLTAGE, CH_CURRENT, CH_TEMPERATURE, CH_COUNT } channel_t;
typedef enum { STATE_NORMAL, STATE_ALERT, STATE_FAULT } state_t;
typedef enum { EVT_NONE, EVT_ALERT_RAISED, EVT_ALERT_CLEARED } event_t;

typedef struct { state_t last[CH_COUNT]; } monitor_t;

void        monitor_init(monitor_t *m);
state_t     monitor_classify(int value, int threshold);
event_t     monitor_update(monitor_t *m, channel_t ch, state_t now);
const char *state_name(state_t s);
const char *event_name(event_t e);

#endif
