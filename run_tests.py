#!/usr/bin/env python3
"""Builds the simulator, runs the validation cases and writes the evidence."""
import csv, json, os, subprocess, sys

os.chdir(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(".", "monitor.exe" if os.name == "nt" else "monitor")
CFLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror"]
SOURCES = ["src/main.c", "src/monitor.c", "src/sensor_sim.c"]
for d in ("output", "evidence"):
    os.makedirs(d, exist_ok=True)

def run(cmd):
    p = subprocess.run(cmd, capture_output=True, text=True)
    return p.returncode, p.stdout + p.stderr

def rows(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))

def simulate(tid, source, out):
    if os.path.exists(out):
        os.remove(out)                      # never check a stale output
    code, log = run([EXE, source, out])
    with open(f"evidence/{tid}.log", "w") as f:
        f.write(f"$ monitor {source} {out}\n{log}exit code: {code}\n")
    return code, (rows(out) if os.path.exists(out) else [])

build = ["gcc", *CFLAGS, "-o", EXE, *SOURCES]
code, log = run(build)
with open("evidence/build.log", "w") as f:
    f.write("$ " + " ".join(build) + f"\n{log}exit code: {code}\n")
if code:
    sys.exit("build failed:\n" + log)

results = []
def record(tid, name, expected, observed, evidence):
    results.append([tid, name, expected, observed,
                    "PASS" if expected == observed else "FAIL", evidence])

# T01: every supplied row, checked against a separate Python calculation
src = rows("data/practice-data.csv")
want = ["ALERT" if int(r["value"]) > int(r["threshold"]) else "NORMAL" for r in src]
code, got = simulate("T01", "data/practice-data.csv", "output/simulation-output.csv")
match = sum(g["sample_id"] == s["sample_id"] and g["state"] == w
            for g, s, w in zip(got, src, want))
record("T01", "Normal input",
       f"exit=0; rows={len(src)}; alert={want.count('ALERT')}; matching={len(src)}",
       f"exit={code}; rows={len(got)}; alert={sum(g['state']=='ALERT' for g in got)}; matching={match}",
       "evidence/T01.log; output/simulation-output.csv")

# T02: empty file, then rows with missing fields
c1, got1 = simulate("T02a", "tests/synthetic_empty.csv", "output/T02a.csv")
c2, got2 = simulate("T02b", "tests/synthetic_missing_fields.csv", "output/T02b.csv")
record("T02", "Missing or empty input",
       "empty exit=2 rows=0; missing exit=1 states=FAULT/FAULT/FAULT",
       f"empty exit={c1} rows={len(got1)}; missing exit={c2} states={'/'.join(g['state'] for g in got2)}",
       "evidence/T02a.log; evidence/T02b.log; output/T02b.csv")

# T03: values that break documented constraints
code, got = simulate("T03", "tests/synthetic_constraints.csv", "output/T03.csv")
record("T03", "Constraint violation",
       "exit=1; states=FAULT/FAULT/FAULT/FAULT/ALERT",
       f"exit={code}; states={'/'.join(g['state'] for g in got)}",
       "evidence/T03.log; output/T03.csv")

# T04: boundary values and state transitions; a FAULT must keep the last state
code, got = simulate("T04", "tests/synthetic_boundary.csv", "output/T04.csv")
record("T04", "Threshold boundary and transitions",
       "NORMAL:NONE NORMAL:NONE ALERT:ALERT_RAISED FAULT:NONE ALERT:NONE NORMAL:ALERT_CLEARED",
       " ".join(f"{g['state']}:{g['event']}" for g in got),
       "evidence/T04.log; output/T04.csv")

# T05: input file does not exist
code, got = simulate("T05", "tests/does_not_exist.csv", "output/T05.csv")
record("T05", "Input file not found", "exit=2; rows=0",
       f"exit={code}; rows={len(got)}", "evidence/T05.log")

# T06: the supplied JSON holds the same records as the CSV
with open("data/mock-input.json") as f:
    js = [{k: str(v) for k, v in r.items()} for r in json.load(f)]
record("T06", "Supplied JSON matches CSV", "records=24; identical=True",
       f"records={len(js)}; identical={js == src}",
       "data/mock-input.json; data/practice-data.csv")

with open("evidence/validation-results.csv", "w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow("test_id,test_case,expected,observed,pass_fail,evidence".split(","))
    w.writerows(results)

report = "".join(f"{r[0]} {r[4]}  {r[1]}\n    expected: {r[2]}\n    observed: {r[3]}\n" for r in results)
report += f"{sum(r[4]=='PASS' for r in results)}/{len(results)} passed\n"
with open("evidence/test-run.log", "w") as f:
    f.write(report)
print(report, end="")
sys.exit(0 if all(r[4] == "PASS" for r in results) else 1)
