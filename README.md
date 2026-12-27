# Task 02: Simulate firmware (simulated sensor monitor)

All data is **synthetic / fictional practice data**. No real hardware, accounts or personal records are used.

## What it does
A simulated driver reads one sensor sample at a time from a CSV file, checks it, and applies threshold state logic.

| State | Condition |
|---|---|
| NORMAL | value <= threshold |
| ALERT | value > threshold |
| FAULT | sample is missing data or breaks a constraint |

Each sensor (voltage, current, temperature) keeps its own last state, starting at NORMAL.
An event is reported on change: ALERT_RAISED (to ALERT) or ALERT_CLEARED (to NORMAL).
A FAULT raises no event and keeps the last good state.

## Workflow (original to output)
data/practice-data.csv (original, unchanged)
-> sensor_read() parses and validates one row
-> monitor_classify() and monitor_update() set state and event
-> output/simulation-output.csv (the six input fields plus state, event, reason)

## Tools
C11, GCC 13.3.0, Python 3.13.18 (test script only, standard library). Developed and tested on Linux.

## Run it
You need gcc and Python 3 on your PATH. From this folder:

    python3 run_tests.py          (on Windows: python run_tests.py)

This builds the program, runs all cases, and rewrites output/ and evidence/.

To build and run by hand:

    gcc -std=c11 -Wall -Wextra -o monitor src/main.c src/monitor.c src/sensor_sim.c
    ./monitor data/practice-data.csv output/simulation-output.csv     (Windows: monitor.exe ...)

Exit code: 0 = all rows valid, 1 = at least one FAULT, 2 = could not run.

## Result on the practice data
24 rows: 11 NORMAL, 13 ALERT, 0 FAULT.

## Validation
| ID | Case | Result |
|---|---|---|
| T01 | Normal input, all 24 rows compared with a separate Python calculation | PASS |
| T02 | Empty file, and rows with missing fields | PASS |
| T03 | Out-of-range, unknown sensor, non-number | PASS |
| T04 | Below / equal / above threshold, alert clearing, FAULT keeps state | PASS |
| T05 | Input file not found | PASS |
| T06 | mock-input.json holds the same 24 records as the CSV | PASS |

Expected and observed values: evidence/validation-results.csv (columns follow validation-template.csv).
Console logs: evidence/*.log. Files named tests/synthetic_* were created for testing.

## Baseline
No Task 01 output was available, so a small baseline was worked by hand from the supplied rows,
as the learning guide allows.

| Row | Value / threshold | Expected state |
|---|---|---|
| SAMPLE-0001 | 42 / 60 | NORMAL |
| SAMPLE-0002 | 14 / 57 | NORMAL |
| SAMPLE-0003 | 71 / 56 | ALERT |
| SAMPLE-0004 | 87 / 48 | ALERT |

## Assumptions and decisions
- Equal to the threshold is NORMAL; only strictly above is ALERT.
- value and threshold are integers from 0 to 100. The data does not state a range or units.
- The threshold is taken from each row, because it changes from sample to sample.
- status (open / pending / closed) is validated and copied through. Its meaning is not defined,
  so it does not affect the state.
- Missing values are never filled in; the row is marked FAULT with a reason.
- C was chosen because it is common in firmware. monitor.c has no file I/O, so the logic is separate from the simulated driver.
- The CSV is the input, as the task brief says.

## Limitations
- Simulation only: no microcontroller, ADC, interrupts or real timing.
- No hysteresis or debounce, so a value hovering near the threshold would toggle the alert.
- Rows are processed in file order; timestamps are checked for format only, not order or calendar validity.
- Duplicate sample_id values are not detected.
- Plain CSV only: quoted fields are not supported, and lines must be under 255 characters.
- An embedded NUL byte in a line is not detected.
- On Windows the input-overwrite guard compares file names only.
