"""Process test of `midigenesis_ws compose` (research mismatch item 12: the full-song revision loop as a product verb).

Usage: compose_cli_check.py WS_EXE WORK_DIR
Checks: create a workspace; refusals with nothing written (unknown option, --rounds outside 0..3, unknown preset, a
missing workspace); compose a short song offline (--form A:8,B:8) with one critique round: JSON report with stages,
review stop, zero provider calls, a proposal on a draft branch and main unchanged; the proposal exports as MIDI with
`export --branch`; main's history is unchanged; the text form names the branch and says main is unchanged. Prints
"compose_cli_check: OK" on success; exits 1 with "FAIL ..." lines otherwise. Standard library only; offline.
"""
import json
import shutil
import subprocess
import sys
from pathlib import Path

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL " + what)


def run(exe, *args):
    p = subprocess.run([exe] + [str(a) for a in args], capture_output=True, timeout=300)
    return p.returncode, p.stdout.decode("utf-8", "replace"), p.stderr.decode("utf-8", "replace")


def run_json(exe, *args):
    rc, out, err = run(exe, *args, "--json")
    try:
        return rc, json.loads(out), err
    except ValueError:
        return rc, None, out + err


def branches(exe, ws):
    rc, j, err = run_json(exe, "info", ws)
    return [b["name"] for b in j["branches"]] if j else []


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    exe, work = sys.argv[1], Path(sys.argv[2])
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    ws = work / "song"
    rc, j, err = run_json(exe, "create", ws, "--title", "Compose route")
    check(rc == 0, "create: rc=%d %s" % (rc, err))
    rc, hist_before, err = run_json(exe, "history", ws)
    before = branches(exe, ws)

    rc, out, err = run(exe, "compose", ws, "--provider", "claude")
    check(rc == 2, "unknown option refused with exit 2: rc=%d" % rc)
    rc, out, err = run(exe, "compose", ws, "--rounds", "9")
    check(rc == 2, "--rounds 9 refused with exit 2: rc=%d" % rc)
    rc, out, err = run(exe, "compose", ws, "--preset", "no_such_preset")
    check(rc == 2 and "unknown preset" in err, "unknown preset refused: rc=%d %s" % (rc, err))
    rc, out, err = run(exe, "compose", work / "missing")
    check(rc != 0, "missing workspace refused: rc=%d" % rc)
    check(branches(exe, ws) == before, "refusals wrote nothing")

    rc, j, err = run_json(exe, "compose", ws, "--preset", "progressive_trance", "--form", "A:8,B:8", "--seed", "11",
                          "--title", "Short study", "--rounds", "1")
    check(rc == 0 and j and j.get("ok"), "compose: rc=%d %s" % (rc, j or err))
    if j:
        rep = j["report"]
        check(j["title"] == "Short study" and rep["bars"] == 16, "title and bars: %s %s" % (j["title"], rep["bars"]))
        check([s["name"] for s in rep["stages"]] == ["plan", "foundation", "rhythm", "orchestration", "review"],
              "stages: %s" % [s["name"] for s in rep["stages"]])
        check(rep["critique_stop"] != "" and rep["calls"] == 0 and j["provider_calls"] == 0 and rep["variant"] == "offline",
              "offline review: %s" % rep["critique_stop"])
        check(j["main_unchanged"] is True, "main unchanged")
        branch = j["proposal"]["branch"]
        check(branch and branch != "main" and branch in branches(exe, ws), "proposal branch %s listed" % branch)
        mid = work / "proposal.mid"
        rc, ej, err = run_json(exe, "export", ws, "--branch", branch, "--out", mid)
        check(rc == 0 and mid.exists() and mid.stat().st_size > 100, "export of the proposal: rc=%d %s" % (rc, ej or err))
    rc, hist_after, err = run_json(exe, "history", ws)
    check(hist_before == hist_after, "main's history unchanged")

    rc, out, err = run(exe, "compose", ws, "--form", "A:8", "--rounds", "0")
    check(rc == 0 and "main unchanged" in out and "no provider was contacted" in out and "draft branch" in out,
          "text form: rc=%d %s %s" % (rc, out, err))
    rc, out, err = run(exe, "--help")
    check("midigenesis_ws compose DIR" in out, "usage lists compose")

    if FAILS:
        return 1
    print("compose_cli_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
