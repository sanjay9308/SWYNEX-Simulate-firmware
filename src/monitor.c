#include "monitor.h"

void monitor_init(monitor_t *m)
{
    for (int i = 0; i < CH_COUNT; i++)
        m->last[i] = STATE_NORMAL;      /* power-on default */
}

/* ALERT only when value is strictly above threshold. */
state_t monitor_classify(int value, int threshold)
{
    return value > threshold ? STATE_ALERT : STATE_NORMAL;
}

/* Each channel keeps its own state. Call only with NORMAL or ALERT:
 * a faulty sample must not change the last good state. */
event_t monitor_update(monitor_t *m, channel_t ch, state_t now)
{
    state_t before = m->last[ch];
    m->last[ch] = now;
    if (before == now)
        return EVT_NONE;
    return now == STATE_ALERT ? EVT_ALERT_RAISED : EVT_ALERT_CLEARED;
}

const char *state_name(state_t s)
{
    static const char *const n[] = { "NORMAL", "ALERT", "FAULT" };
    return n[s];
}

const char *event_name(event_t e)
{
    static const char *const n[] = { "NONE", "ALERT_RAISED", "ALERT_CLEARED" };
    return n[e];
}
