"""MG-3687: a review plan's occurrence lock on the funk-002 dev fixture (BASS section 3, one transposed note).
    a lock on the edited note refuses the candidate before scoring (chart.lock.occurrence_changed in the reason);
    a lock on an untouched BASS note passes with the same scores as the run without a lock;
    a wrong pin is refused (stale occurrence lock); a run without a lock carries no lock work.

    python -I -B occurrence_lock_test.py BIN_DIR
"""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

BIN = Path(sys.argv[1]).resolve()
os.environ.setdefault("MG_BIN_DIR", str(BIN))
HERE = Path(__file__).resolve().parents[1]
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
import review_evidence as ev  # noqa: E402

FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"
EXE = ".exe" if os.name == "nt" else ""
failures = []


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def traces(node):
    """Every mg.edit.trace/1 object inside a review result."""
    if isinstance(node, dict):
        if node.get("schema") == "mg.edit.trace/1":
            yield node
        for v in node.values():
            yield from traces(v)
    elif isinstance(node, list):
        for v in node:
            yield from traces(v)


with tempfile.TemporaryDirectory(prefix="mg-lock-review-") as temp:
    temp = Path(temp)
    edits = temp / "edits.json"
    edits.write_text(json.dumps([{"transpose": 12, "note_indices": [1]}]), encoding="utf-8")

    def review(plan=None, code=0):
        cmd = [sys.executable, "-I", str(HERE / "chart_review.py"), str(FIXTURE), "--dialect", "funk", "--weights", "funk",
               "--section", "3", "--lane", "BASS", "--lead", "GTL", "--bin-dir", str(BIN), "--edits", str(edits),
               "--sha256", ev.file_hash(FIXTURE), "--seconds", "90"]
        if plan is not None:
            (temp / "plan.json").write_text(json.dumps(plan), encoding="utf-8")
            cmd += ["--plan", str(temp / "plan.json")]
        child = subprocess.run(cmd, capture_output=True, timeout=180, stdin=subprocess.DEVNULL)
        check(child.returncode == code, "review exit %d: %s" % (child.returncode, child.stderr[:400]))
        return json.loads(child.stdout if code == 0 else child.stderr)

    plain = review()
    row = plain["results"][0]
    check("scores" in row, "the unlocked candidate is scored")
    found = list(traces(row))
    check(len(found) == 1 and found[0]["occurrences"], "one edit trace with occurrences")
    edited = found[0]["occurrences"][0]["ids"]["midi_before"]

    side = temp / "base.occ.json"
    subprocess.run([str(BIN / ("midigenesis" + EXE)), "midi-export", str(FIXTURE), "--dialect", "funk",
                    "--out", str(temp / "base.mid"), "--occurrences", str(side)], check=True, capture_output=True)
    rows = json.loads(side.read_text(encoding="utf-8"))["rows"]
    hit = [r for r in rows if r["midi_id"] == edited]
    check(len(hit) == 1, "the edited note is in the base sidecar")
    lane, locked = hit[0]["lane"], hit[0]["logical_id"]
    touched = {o["ids"]["midi_before"] for o in found[0]["occurrences"]}
    free = next(r["logical_id"] for r in rows if r["lane"] == lane and r["logical_id"] and r["midi_id"] not in touched)

    def lock(name, hook):
        out = temp / name
        subprocess.run([str(BIN / ("midigenesis" + EXE)), "occurrences", "lock", "--sidecar", str(side), "--lead", lane,
                        "--hook", hook, "--out", str(out)], check=True, capture_output=True)
        return dict(path=str(out), sha256=ev.file_hash(out))

    refused = review(dict(occurrence_lock=lock("edited.lock.json", locked)))["results"][0]
    check(refused.get("status") == "refused" and "scores" not in refused, "a locked edit is refused before scoring")
    check("chart.lock.occurrence_changed" in refused.get("reason", "") and locked in refused.get("reason", ""),
          "the reason names the code and the logical id: %s" % refused.get("reason"))

    kept = review(dict(occurrence_lock=lock("free.lock.json", free)))["results"][0]
    check("scores" in kept and kept["scores"] == row["scores"], "an untouched lock passes with unchanged scores")

    stale = dict(occurrence_lock=dict(lock("stale.lock.json", free), sha256="0" * 64))
    error = review(stale, code=2)
    check("stale occurrence lock" in json.dumps(error), "a wrong pin is refused: %s" % error)

# A step without an edit trace: unchanged bytes pass, changed bytes are refused (chart.lock.untraced).
import chart_review as cr  # noqa: E402
with tempfile.TemporaryDirectory(prefix="mg-lock-untraced-") as temp:
    temp = Path(temp)
    same, other = temp / "same.mgchart", temp / "other.mgchart"
    same.write_bytes(FIXTURE.read_bytes())
    other.write_bytes(FIXTURE.read_bytes() + b"\n")

    class Stub:
        work = temp
        lock = dict(sidecar=temp / "unused.json", chart=ev.file_hash(FIXTURE), path=temp / "unused.lock.json")
    chain = cr.LockChain(Stub())
    chain.step(same, None)
    check(chain.joins == [], "an unchanged step without a trace passes and adds no join")
    try:
        chain.step(other, None)
        check(False, "a changed step without a trace must be refused")
    except ValueError as error:
        check(str(error).startswith("chart.lock.untraced"), "untraced code: %s" % error)
    chain.check()   # no joins: nothing to check

if failures:
    sys.exit(1)
print("occurrence_lock_test: OK")
