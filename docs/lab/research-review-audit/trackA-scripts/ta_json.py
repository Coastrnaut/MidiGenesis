"""Track A pinned JSON helper (standard library only). Run with `python3 -I` (Linux, Mac) or `py -3 -I` (Windows).

  ta_json.py record RESULT.json OUT        record result.json minus the runner's added keys (rule B2)
  ta_json.py analyze ANALYZE.json OUT      `.result.result` of an `entry analyze --json` envelope, same keys removed
  ta_json.py analyze ANALYZE.json OUT --stop
                                           the same for an entry that ended on a stage's `stop` object (E56, E58):
                                           `.result.result.stop`; refused when the envelope has no such object
  ta_json.py root STEPS.json NEWROOT       a SCRATCH copy of steps.json: set the top-level `root` to the absolute path
                                           NEWROOT and print the old value; a file without `root` stays as it is
  ta_json.py strip FILE OUT --mode M --of-record true|false [--commit SHA]
                                           drop only the top-level `mode` and `of_record` after checking their values;
                                           with --commit, check `evidence_source_commit` (it stays in OUT)
  ta_json.py diff A B [--same PA PB]...    every differing leaf of two JSON files (rule M2/G3)

OUT is canonical JSON: sorted keys, indent 1, UTF-8, LF. Exit 0 ok, 1 difference or failed check, 2 usage or input.
"""
import json
import math
import os
import struct
import sys

# run.cpp at 3190b5597 (finishWith: in.addOrder) plus finish() `fallback_used` (run_render.cpp): the keys the runner
# sets on top of the analysis result. finish() overwrites a key of that name in the result, so both sides drop it.
RUNNER_KEYS = ("schema", "entry", "entry_sha256", "mode", "of_record", "weight", "family", "moves", "support_rule",
               "exclusions", "paper_consequence", "margin", "fallback_used")
# equiv_compare.cpp defaultExclusions() at 3190b5597: dropped at every depth, as the tool does.
TIME_HOST_KEYS = {"started_utc", "ended_utc", "utc", "timestamp", "duration_s", "duration_ms", "elapsed_s",
                  "elapsed_ms", "host", "hostname", "pid", "cwd", "run_id", "run_utc"}
STAT_KEYS = {"estimate", "interval", "lo", "hi", "p", "p_raw", "hl", "mde"}  # equiv_classes.h statisticKeys()


def load(path):
    with open(path, "rb") as f:
        return json.loads(f.read().decode("utf-8"))


def save(obj, path):
    with open(path, "wb") as f:
        f.write((json.dumps(obj, sort_keys=True, indent=1, ensure_ascii=False) + "\n").encode("utf-8"))


def without_runner_keys(obj):
    if not isinstance(obj, dict):
        sys.exit("error: the result is not a JSON object")
    return {k: v for k, v in obj.items() if k not in RUNNER_KEYS}


def kind(x):
    return "bool" if isinstance(x, bool) else type(x).__name__


def ulps(a, b):  # distance in representable doubles
    def key(x):
        u = struct.unpack("<Q", struct.pack("<d", x))[0]
        return u if u < 2 ** 63 else -(u - 2 ** 63)
    return abs(key(a) - key(b))


def tool_class(key, a, b):  # equiv_classes.h valueClassName(): the tool's class, shown as a hint only
    k = key.lower()
    log_exp = any(s in k for s in ("log", "exp", "entropy", "information", "tension", "fit"))
    if k in STAT_KEYS:
        return "statistic"
    if log_exp:
        return "log_exp"
    if "corr" in k:
        return "correlation"
    if "rate" in k or "ratio" in k or (0 <= a <= 1 and 0 <= b <= 1):
        return "ratio"
    return "float_unclassed"


def walk(a, b, path, last, same, out, count):
    if kind(a) != kind(b):  # int against float is a difference, as in the tool
        out.append((path, "type", a, b))
        return
    if isinstance(a, dict):
        for k in sorted(set(a) | set(b)):
            if k in TIME_HOST_KEYS:
                continue
            p = f"{path}.{k}"
            if k not in a or k not in b:
                out.append((p, "missing", a.get(k, "<absent>"), b.get(k, "<absent>")))
            else:
                walk(a[k], b[k], p, k, same, out, count)
        return
    if isinstance(a, list):
        for i in range(max(len(a), len(b))):
            p = f"{path}[{i}]"
            if i >= len(a) or i >= len(b):
                out.append((p, "missing", a[i] if i < len(a) else "<absent>", b[i] if i < len(b) else "<absent>"))
            else:
                walk(a[i], b[i], p, last, same, out, count)
        return
    count[0] += 1
    if isinstance(a, str):
        for pa, pb in same:
            a, b = a.replace(pa, "<run>"), b.replace(pb, "<run>")
    if a != b or (isinstance(a, float) and repr(a) != repr(b)):
        out.append((path, "value", a, b, last))


def diff(a_path, b_path, same):
    out, count = [], [0]
    walk(load(a_path), load(b_path), "$", "", same, out, count)
    print("path\tkind\ta\tb\tabs\trel\tulp\ttool_class\tabs<=1e-9\tabs<=1e-7\tulp<=4\trel<=1e-12\tmac72\tmac72_logexp")
    for d in out:
        path, what, a, b = d[:4]
        row = [path, what, json.dumps(a), json.dumps(b)]
        if what == "value" and isinstance(a, float) and isinstance(b, float) and math.isfinite(a) and math.isfinite(b):
            ab = abs(a - b)
            rel = ab / max(abs(a), abs(b))
            mac = max(1e-9 * max(abs(a), abs(b)), 1e-12)  # section 7.2
            row += [repr(ab), repr(rel), str(ulps(a, b)), tool_class(d[4], a, b), str(ab <= 1e-9), str(ab <= 1e-7),
                    str(ulps(a, b) <= 4), str(rel <= 1e-12), str(ab <= mac), str(ab <= min(1e-7, mac))]
        print("\t".join(row))
    print(f"# leaves_compared {count[0]}, differences {len(out)}")
    if count[0] == 0:
        print("# FAIL: no leaf compared")
        return 1
    return 1 if out else 0


def main(argv):
    if len(argv) >= 3 and argv[0] == "record":
        save(without_runner_keys(load(argv[1])), argv[2])
        return 0
    if len(argv) >= 3 and argv[0] == "analyze":
        env = load(argv[1])
        if env.get("ok") is not True:
            sys.exit("error: the envelope is not ok")
        result = env["result"]["result"]
        if argv[3:] == ["--stop"]:
            if not isinstance(result.get("stop"), dict):
                sys.exit("error: the envelope holds no stop object")
            result = result["stop"]
        elif argv[3:]:
            sys.exit("error: unknown option")
        save(without_runner_keys(result), argv[2])
        return 0
    if len(argv) == 3 and argv[0] == "root":
        steps = load(argv[1])
        if not isinstance(steps.get("root"), str):
            print("no top-level root; unchanged")
            return 0
        if not os.path.isabs(argv[2]):
            sys.exit("error: NEWROOT is not an absolute path")
        print(f"root: {steps['root']} -> {argv[2]}")
        steps["root"] = argv[2]
        save(steps, argv[1])
        return 0
    if len(argv) >= 7 and argv[0] == "strip" and argv[3] == "--mode" and argv[5] == "--of-record":
        doc, bad = load(argv[1]), []
        if doc.get("mode") != argv[4]:
            bad.append(f"mode {doc.get('mode')!r} != {argv[4]!r}")
        if doc.get("of_record") is not (argv[6] == "true"):
            bad.append(f"of_record {doc.get('of_record')!r} != {argv[6]}")
        if len(argv) >= 9 and argv[7] == "--commit" and doc.get("evidence_source_commit") != argv[8]:
            bad.append(f"evidence_source_commit {doc.get('evidence_source_commit')!r} != {argv[8]}")
        save({k: v for k, v in doc.items() if k not in ("mode", "of_record")}, argv[2])
        for b in bad:
            print("FAIL:", b)
        return 1 if bad else 0
    if len(argv) >= 3 and argv[0] == "diff":
        rest, same = argv[3:], []
        while len(rest) >= 3 and rest[0] == "--same":
            same.append((rest[1], rest[2]))
            rest = rest[3:]
        return diff(argv[1], argv[2], same)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
