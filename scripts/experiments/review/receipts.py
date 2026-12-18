"""MG-3650: write-once run receipts for experiment and Morph runs, and the paired cold-run speed comparison.

A receipt records one finished or stopped run: its cache state (cold, warm or mixed, with reused and computed counts),
wall time, the CPU time of the run's own process tree (its own job object on Windows), the worker count and the binary
and script hashes. It is written once as receipts/run-NNNN.json and never replaced; a rerun takes the next number.
Receipts are evidence only: they change no score, ranking, verdict, acceptance or exit code.

    python -I receipts.py speed --arm NAME R1 R2 R3 [...] --arm NAME R4 R5 R6 [...]

The speed command pairs two arms of at least 3 cold runs each, in alternating start order, and refuses anything else
(a warm or mixed run, CPU from another scope, too few or unequal runs, two runs of one arm in a row, a damaged
receipt, or an arm whose builds differ).
"""
import argparse
import json
import os
from pathlib import Path
import statistics
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import review_evidence as ev  # noqa: E402  (canonical JSON and hashes through mg_evidence review-serve)

SCHEMA = "mg.run.receipt/1"
OWN_SCOPES = ("runner process tree (own job object)", "runner process and waited-for children")
MIN_COLD = 3
_JOB = []


def cpu_seconds():
    """(CPU seconds, scope) of this run's process tree. On Windows the runner puts itself in its own job object
    once (nested inside any job it was started in), so the job's accounting covers the runner and every native
    child it starts afterwards, not the containing job. Elsewhere: this process and its waited-for children."""
    if os.name == "nt":
        import ctypes as ct
        k = ct.windll.kernel32
        k.CreateJobObjectW.restype = k.GetCurrentProcess.restype = ct.c_void_p
        k.AssignProcessToJobObject.argtypes = [ct.c_void_p, ct.c_void_p]
        k.QueryInformationJobObject.argtypes = [ct.c_void_p, ct.c_int, ct.c_void_p, ct.c_ulong, ct.c_void_p]
        if not _JOB:
            job = k.CreateJobObjectW(None, None)
            _JOB.append(job if job and k.AssignProcessToJobObject(job, k.GetCurrentProcess()) else None)
        counters = (ct.c_int64 * 6)()
        if _JOB[0] and k.QueryInformationJobObject(_JOB[0], 1, ct.byref(counters), ct.sizeof(counters), None):
            return (counters[0] + counters[1]) / 1e7, OWN_SCOPES[0]
        return process_cpu(), "runner process only (no job object; native children not counted)"
    usage = os.times()
    return sum(usage[:4]), OWN_SCOPES[1]


def process_cpu():
    """CPU seconds of this Python process alone (user plus system)."""
    usage = os.times()
    return usage[0] + usage[1]


def cache_state(reused, computed):
    """cold: nothing reused from earlier runs; warm: everything reused; mixed: some of each."""
    return "cold" if not reused else "warm" if not computed else "mixed"


def build(kind, started_ns, stop, wall, cpu, scope, workers, reused, computed, hashes, inputs, report=None):
    """The receipt body and its fingerprint. CPU time from any scope but the run's own is recorded as missing."""
    own = scope in OWN_SCOPES
    body = dict(schema=SCHEMA, kind=kind, started_ns=started_ns,
                started_utc=time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(started_ns / 1e9)), stop=stop,
                wall_seconds=round(wall, 4), cpu_seconds=round(cpu, 4) if own and cpu is not None else None,
                cpu_scope=scope, cpu_scope_own=own, workers=workers,
                cache=dict(state=cache_state(reused, computed), reused=reused, computed=computed),
                hashes=dict(binaries={k: v for k, v in hashes.items() if not k.endswith(".py")},
                            scripts={k: v for k, v in hashes.items() if k.endswith(".py")}),
                inputs=inputs, report=report)
    return dict(body, sha256=ev.fingerprint(body))


def own_hashes():
    """This module's hash, added to every receipt's script hashes."""
    return {"receipts.py": ev.file_hash(Path(__file__).resolve())}


def write_numbered(folder, prefix, data):
    """Write data as FOLDER/PREFIX-NNNN.json, never replacing a file: the next free number is taken."""
    folder = Path(ev.safe(folder))
    folder.mkdir(parents=True, exist_ok=True)
    taken = [p.stem[len(prefix) + 1:] for p in folder.glob(prefix + "-*.json")]
    n = 1 + max([int(t) for t in taken if t.isdigit()], default=0)
    while True:
        path = folder / ("%s-%04d.json" % (prefix, n))
        try:
            with path.open("xb") as f:
                f.write(data)
            return path, n
        except FileExistsError:
            n += 1


def write(folder, receipt):
    """Write a receipt once as run-NNNN.json; returns (path, number)."""
    path, n = write_numbered(folder, "run", (ev.canonical(receipt, "indent1") + "\n").encode())
    return path, n


def load(path):
    data = json.loads(Path(ev.safe(path)).read_bytes())
    ev.require(isinstance(data, dict) and data.get("schema") == SCHEMA, "speed.damaged: %s is not a run receipt" % path)
    body = {k: v for k, v in data.items() if k != "sha256"}
    ev.require(ev.fingerprint(body) == data.get("sha256"), "speed.damaged: %s changed after it was written" % path)
    return data


def speed(arms):
    """arms: [(name, [(file, receipt), ...]), (name, [...])]. Pairs cold runs in alternating order or refuses."""
    ev.require(len(arms) == 2, "speed.unpaired: give exactly two arms")
    for name, runs in arms:
        for f, r in runs:
            ev.require(r["cache"]["state"] == "cold", "speed.not_cold: %s is %s (reused %d)" % (
                f, r["cache"]["state"], r["cache"]["reused"]))
            ev.require(r["cpu_scope_own"] and r["cpu_seconds"] is not None,
                       "speed.cpu_scope: %s CPU scope '%s' is not the run's own" % (f, r["cpu_scope"]))
        ev.require(len(runs) >= MIN_COLD, "speed.too_few: arm %s has %d cold runs, at least %d needed" % (
            name, len(runs), MIN_COLD))
        ev.require(all(r["hashes"] == runs[0][1]["hashes"] and r["workers"] == runs[0][1]["workers"] for _, r in runs),
                   "speed.arm_mixed: arm %s mixes builds or workers" % name)
    ev.require(len(arms[0][1]) == len(arms[1][1]), "speed.unpaired: arms have %d and %d runs" % (
        len(arms[0][1]), len(arms[1][1])))
    ev.require(len({r["kind"] for _, runs in arms for _, r in runs}) == 1, "speed.kind_mixed: experiment and Morph runs")
    order = sorted((r["started_ns"], i) for i, (_, runs) in enumerate(arms) for _, r in runs)
    ev.require(all(a[1] != b[1] for a, b in zip(order, order[1:])), "speed.not_alternating: runs of one arm in a row")
    a, b = ([r for r in sorted(runs, key=lambda x: x[1]["started_ns"])] for _, runs in arms)
    pairs = [dict(a=fa, b=fb, wall_a=ra["wall_seconds"], wall_b=rb["wall_seconds"], cpu_a=ra["cpu_seconds"],
                  cpu_b=rb["cpu_seconds"]) for (fa, ra), (fb, rb) in zip(a, b)]
    wall = statistics.median(p["wall_b"] / p["wall_a"] for p in pairs)
    cpu = statistics.median(p["cpu_b"] / p["cpu_a"] for p in pairs) if all(p["cpu_a"] for p in pairs) else None
    summary = "SPEED cold %d pairs: %s/%s wall median %.4f (%+.2f%%)" % (
        len(pairs), arms[1][0], arms[0][0], wall, 100 * (wall - 1))
    summary += "; CPU median %.4f (%+.2f%%)" % (cpu, 100 * (cpu - 1)) if cpu is not None else "; CPU median n/a"
    return dict(arms=[arms[0][0], arms[1][0]], pairs=pairs, wall_ratio_median=round(wall, 6),
                cpu_ratio_median=None if cpu is None else round(cpu, 6), summary=summary)


def main(argv=None):
    parser = argparse.ArgumentParser(prog="receipts.py", description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    s = sub.add_parser("speed", help="pair at least 3 cold runs per arm in alternating order")
    s.add_argument("--arm", nargs="+", action="append", required=True, metavar=("NAME", "RECEIPT"),
                   help="an arm name followed by its receipt files")
    args = parser.parse_args(argv)
    try:
        arms = [(a[0], [(f, load(f)) for f in a[1:]]) for a in args.arm]
        result = speed(arms)
    except (ValueError, OSError, KeyError, TypeError) as error:
        print(json.dumps(dict(error=str(error))), file=sys.stderr)
        return 2
    print(json.dumps(result, allow_nan=False))
    print(result["summary"], file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
