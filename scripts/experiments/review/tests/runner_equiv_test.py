"""MG-3697: scripted runs of experiment.run(), recorded once from the old loop and replayed through the new one.

Each case runs run() on the funk-002 dev fixture with scripted stand-ins for everything that is not a decision: the
clock, the CPU counters, machine pressure, the run id and start time, the comparisons, reproof, acceptance and the guards. Every file
the run writes (in write order) and the returned report (json.dumps text, keys unsorted, as stdout prints it) are
compared byte for byte. Only the experiment.py digest and the fingerprints made from it (the build fingerprint, the sha256
of each kept report copy, which holds that fingerprint, and each run receipt's sha256, whose body lists both) are masked, because they change by design; the clock is
scripted, so every time field must match.

    python -I -B runner_equiv_test.py [BIN_DIR] [--record]

--record writes runner_equiv.expected.json; run it only at the base revision named there (tasks.md T003).
No model, network or private file is used.
"""
import base64
from concurrent.futures import wait as real_wait
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time
import types

HERE = Path(__file__).resolve().parents[1]
ROOT = HERE.parents[2]
EXPECTED = Path(__file__).resolve().parent / "runner_equiv.expected.json"
FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"
EXE = ".exe" if os.name == "nt" else ""
args = [a for a in sys.argv[1:] if a != "--record"]
RECORD = "--record" in sys.argv[1:]
BIN = Path(args[0] if args else os.environ["MG_BIN_DIR"]).resolve()
os.environ["MG_BIN_DIR"] = str(BIN)


class Clock:
    """time.monotonic stand-in: every read moves the clock on by `step` seconds (or the next jump, when one is set)."""
    def __init__(self, step=0.25, jumps=None):
        self.now, self.step, self.jumps, self.reads = 1000.0, step, dict(jumps or {}), 0

    def __call__(self):
        self.reads += 1
        self.now += self.jumps.get(self.reads, self.step)
        return self.now


class Pressure:
    """review_queue.Pressure stand-in; `unknown` makes the runner dispatch one choice at a time."""
    def __init__(self, unknown=False):
        self.unknown = unknown

    def busy(self):
        return False


class Done:
    def __init__(self, done):
        self.done = done


def scripted_wait(order):
    """concurrent.futures.wait stand-in: waits for every active comparison, then reports them one at a time in the
    scripted order (the ids of `order` first, then dispatch order), so the completion order is fixed."""
    def wait(active, timeout=None, return_when=None):
        real_wait(list(active), timeout=60)
        names = {f: n for f, n in active.items()} if isinstance(active, dict) else {}
        ranked = sorted(active, key=lambda f: (order.index(names[f]) if names.get(f) in order else len(order)))
        return Done(ranked[:1])
    return wait


def details(name, chart, midi, eligible=True, strict=True, lead="CLAV", extra=None, folder=None):
    """A scored comparison row in readback()'s key order. A proof folder with a manifest is written, so control proofs
    can be checked against it."""
    proof = "cmp-" + name
    (folder / proof).mkdir(parents=True, exist_ok=True)
    (folder / proof / "manifest.json").write_text(json.dumps(dict(id=name)), encoding="utf-8")
    delta = dict(chart=round(chart - 0.80, 6), midi=round(midi - 0.80, 6))
    d = dict(state="completed", status="eligible" if eligible else "both scores must improve", reason=None,
             lead_track="Clav", terms=["harmony.fit"], inspection=None, baseline="b" * 64,
             manifest=ex.digest(folder / proof / "manifest.json"), proof=proof, cached=False, bytes=1000 + len(name),
             actual_changes=ex.cov.actual({}, lead))
    d.update(scores=dict(chart=chart, midi=midi, midi_sha256=ex.fingerprint([name, midi]), hard_gate=True,
                         chart_coverage=1.0, midi_coverage=1.0),
             source_sha256=ex.fingerprint(["chart", name]), delta=delta, eligible=eligible, strict=strict and eligible,
             dual=min(delta.values()) > 1e-9, coverage={}, comparable=True, contacts=0, effects=['["BASS", 2, "velocity"]'],
             metrics=ex.fingerprint([name]), term_values={"melody.motif_recurrence": chart}, points={"melody.motif_recurrence": 10.0},
             edit_fields=["velocity"], key_status="declared", margin_points=100 * (chart - .9), worst_bar=None,
             category_added=0, category_removed=0)
    d.update(extra or {})
    return d


BASELINE = dict(chart=0.80, midi=0.80, midi_sha256="b" * 64, key_estimate=dict(status="declared"),
                bounds=dict(chart=dict(bottlenecks=[dict(metric="melody.motif_recurrence", value=0.80, contribution=0.1)])))


def choice(name, velocity=40, index=1, **more):
    return dict(dict(id=name, bundle=[dict(lane="BASS", section=2, index=index, velocity=velocity)]), **more)


def refused(name, **more):
    """A choice entry() refuses before scoring (a generator setting in an event edit), so its row is invalid."""
    return dict(dict(id=name, bundle=[dict(lane="BASS", section=2, index=1, seed=1)]), **more)


def plan_of(choices, remote=False, **more):
    if remote:   # morph_stdio's form: the parent travels inline and the workspace is the base
        ref = dict(source=(TMP / "inputs" / "parent.mgchart").read_text(encoding="utf-8"), sha256=SRC_SHA,
                   reference_base64=base64.b64encode((TMP / "inputs" / "parent.mid").read_bytes()).decode(),
                   midi_sha256=MID_SHA)
    else:
        ref = dict(source=dict(path="parent.mgchart", sha256=SRC_SHA), midi=dict(path="parent.mid", sha256=MID_SHA))
    ref.update(kit="KIT", mix="MIX", weights="funk", dialect="funk", lead="CLAV", lead_section=2, lane="BASS",
               section=2, plan={})
    return dict(dict(schema="mg.experiment/1", budget=dict(seconds=600, workers=1), question="Scripted run.",
                     reference=ref, choices=choices), **more)


# Each case: plan, outcomes per id ((chart, midi, eligible...) or an exception), and stand-in settings.
def cases():
    two = [choice("a", 40), choice("b", 50), choice("c", 60, control=True)]
    s = [choice("first", 40), choice("dup", 40), choice("then", 50, round=2, when={"first": "strict"}),
         choice("never", 60, round=2, when={"first": "loss"}), choice("late", 70, round=3, when={"far": "scored"}),
         choice("far", 41, index=9999)]
    return {
        "recommendation": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)}),
        "pressure_never_clears": dict(plan=plan_of(two), out={}, capacity=["CPU"], max_wait=0),
        "pressure_clears": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)},
                                capacity=["CPU", "CPU", None]),
        "pressure_unknown": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)},
                                 unknown=True),
        "quiet": dict(plan=plan_of(two), out={}, capacity=["QUIET"]),
        "cancel_before": dict(plan=plan_of(two), out={}, cancel="entry"),
        "cancel_mid_round": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82)}, cancel="a"),
        "cancel_in_verification": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82),
                                                               "c": (0.81, 0.81, False)}, cancel="reprove"),
        "worker_timeout": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": TimeoutError("work timed out")}),
        "worker_failure": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": RuntimeError("reader exploded " + "x" * 500)}),
        "conditional_ceiling": dict(plan=plan_of(two), out={}, ceiling=dict(at_max_span=0.89)),
        "rounds_aliases": dict(plan=plan_of(s), out={"first": (0.86, 0.85), "then": (0.84, 0.83)}),
        "invalid_control": dict(plan=plan_of([choice("a", 40), refused("bad", control=True)]), out={"a": (0.85, 0.84)}),
        "unresolved_control": dict(plan=plan_of([refused("a"), choice("b", 40),
                                                 choice("ctl", 50, round=2, control=True, when={"a": "strict"})]),
                                   out={"b": (0.85, 0.84)}),
        "reproof_failure": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)},
                                reprove_fails=True),
        "groups": dict(plan=plan_of(two, groups=[dict(id="g", primary="a", members=["b"], required=["b"])]),
                       out={"a": (0.85, 0.84), "b": (0.79, 0.81), "c": (0.81, 0.81, False)}),
        "acceptance": dict(plan=plan_of(two), out={"a": (0.85, 0.84, True, dict(note_count_changed=True)),
                                                   "b": (0.83, 0.82, True, dict(category="171-add-remove")),
                                                   "c": (0.81, 0.81, False)}),
        "checkpoint": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)},
                           step=2.0),
        "two_workers": dict(plan=plan_of(two, budget=dict(seconds=600, workers=2)),
                            out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)}, order=["b", "c", "a"]),
        "remote": dict(plan=plan_of(two, remote=True), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)}, remote=True),
        "rerun_old_cancel": dict(plan=plan_of(two), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)},
                                 rerun=True),
        "card": dict(plan=plan_of(two, card=CARD), out={"a": (0.85, 0.84), "b": (0.83, 0.82), "c": (0.81, 0.81, False)}),
    }


CARD = {"schema": "mg.card/1", "question": "Scripted run.", "writer": "claude", "unit": "single",
        "terms": [{"metric": "melody.motif_recurrence", "direction": "up", "minimum": 0.01}],
        "allowed_to_fall": [], "chart_minimum_points": 0.1,
        "protections": {"lead": {"track": "Clav"}, "frozen_fields": ["start", "release"], "keep_doublings": True},
        "sound": {"required": False, "reason": "velocity-only edit"}}


def masked(text, extra=()):
    for raw in (str(TMP), str(TMP).replace("\\", "/"), json.dumps(str(TMP))[1:-1]):
        text = text.replace(raw, "<TMP>")
    for value, name in list(MASKS) + list(extra):
        text = text.replace(value, name)
    return text


def run_case(name, c):
    """Install the stand-ins, run once (twice for a rerun) and return what the run wrote and returned."""
    root = TMP / ("ws-" + name)
    base = root if c.get("remote") else TMP / "inputs"
    work = root / "work"
    clock = Clock(c.get("step", 0.25))
    capacity = list(c.get("capacity", [None]))
    cpu = [10.0]
    writes = []

    def compare(edit, root_, ref, build, seconds):
        cid = edit_ids[ex.fingerprint(edit)]
        if c.get("cancel") == cid:
            (root / "cancel").write_text("{}", encoding="utf-8")
        o = c["out"].get(cid, (0.80, 0.80, False))
        if isinstance(o, Exception):
            raise o
        extra = o[3] if len(o) > 3 else None
        return details(cid, o[0], o[1], o[2] if len(o) > 2 else True, extra=extra, folder=work), BASELINE, None

    def reprove(row, root_, ref, build):
        if c.get("cancel") == "reprove":
            (root / "cancel").write_text("{}", encoding="utf-8")
        if c.get("reprove_fails"):
            raise ValueError("pair drift")
        return dict(chart="work/%s/c.mgchart" % row["proof"], midi="work/%s/c.mid" % row["proof"],
                    source_sha256=row["source_sha256"], midi_sha256=row["scores"]["midi_sha256"], reader="1")

    def atomic(path, obj):
        writes.append(str(Path(path).relative_to(TMP)).replace("\\", "/"))
        return real_atomic(path, obj)

    def capacity_block(root_, pressure):
        return capacity.pop(0) if len(capacity) > 1 else capacity[0]

    def cpu_seconds():
        cpu[0] += 0.5
        return cpu[0], "scripted"

    edit_ids = {}
    real_entry = ex.entry

    def entry(ch, base_, inputs, remote):
        if c.get("cancel") == "entry":
            (root / "cancel").write_text("{}", encoding="utf-8")
        key, edit = real_entry(ch, base_, inputs, remote)
        edit_ids[ex.fingerprint(edit)] = ch["id"]
        return key, edit

    stand_ins = dict(compare=compare, reprove=reprove, atomic=atomic, capacity_block=capacity_block,
                     cpu_seconds=cpu_seconds, process_cpu=lambda: cpu[0] / 2, entry=entry,
                     wait=scripted_wait(c.get("order", [])),
                     acceptance=lambda row, *a: dict(verdict="strict pass" if row.get("note_count_changed") else "refused",
                                                     causes=["scripted"]),
                     audibility_guard=lambda *a: dict(outcome="ok"),
                     conditional_limit=lambda plan, ref: c.get("ceiling"),
                     time=types.SimpleNamespace(monotonic=clock, time=time.time, time_ns=lambda: 1765000000000000000,
                                                    sleep=lambda s: None),
                     uuid=types.SimpleNamespace(uuid4=lambda: types.SimpleNamespace(hex="0" * 32)))
    saved = {k: getattr(ex, k) for k in stand_ins}
    saved_q = (ex.q.Pressure, ex.q.tool_hashes)
    for k, v in stand_ins.items():
        setattr(ex, k, v)
    ex.q.Pressure = lambda: Pressure(c.get("unknown", False))
    ex.q.tool_hashes = lambda: dict(TOOLS)
    outcome = {}
    try:
        for attempt in range(2 if c.get("rerun") else 1):
            if attempt:
                (root / "cancel").write_text("{}", encoding="utf-8")
            try:
                report = ex.run(c["plan"], base, root, None, None, c.get("remote", False), c.get("max_wait", ex.MAX_WAIT))
                outcome["report%d" % attempt] = json.dumps(report, allow_nan=False)
            except Exception as error:   # noqa: BLE001 - the old loop's raise is part of the record
                outcome["report%d" % attempt] = dict(raises=type(error).__name__, message=str(error))
    finally:
        for k, v in saved.items():
            setattr(ex, k, v)
        ex.q.Pressure, ex.q.tool_hashes = saved_q
    receipts = [(json.loads(f.read_text(encoding="utf-8"))["sha256"], "<RECEIPT_SHA>") for f in sorted(root.glob("receipts/*.json"))]
    receipts += [(hashlib.sha256(f.read_bytes()).hexdigest(), "<REPORT_COPY_SHA>") for f in sorted(root.glob("reports/*.json"))]
    for k, v in outcome.items():
        outcome[k] = masked(v, receipts) if isinstance(v, str) else dict(v, message=masked(v["message"], receipts))
    files = {}
    for f in sorted(root.rglob("*")):
        if f.is_file() and f.name not in ("queue.lock", "cancel"):
            files[str(f.relative_to(root)).replace("\\", "/")] = hashlib.sha256(masked(f.read_text("utf-8", "replace"), receipts).encode()).hexdigest()
    outcome.update(writes=[masked(w) for w in writes], files=files, clock_reads=clock.reads)
    return outcome


TMP = Path(tempfile.mkdtemp(prefix="mg-runner-equiv-"))
try:
    pkg = TMP / "package"
    pkg.mkdir()
    for f in HERE.glob("*.py"):
        shutil.copy2(f, pkg / f.name)
    for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
        shutil.copy2(BIN / (name + EXE), pkg / (name + EXE))
    sys.path.insert(0, str(pkg))
    import experiment as ex  # noqa: E402
    real_atomic = ex.atomic
    inputs = TMP / "inputs"
    inputs.mkdir()
    shutil.copyfile(FIXTURE, inputs / "parent.mgchart")
    subprocess.run([str(pkg / ("midigenesis" + EXE)), "midi-export", str(inputs / "parent.mgchart"), "--dialect", "funk",
                    "--out", str(inputs / "parent.mid")], capture_output=True, check=True)
    SRC_SHA, MID_SHA = ex.digest(inputs / "parent.mgchart"), ex.digest(inputs / "parent.mid")
    TOOLS = {"midigenesis": "1" * 64, "mg_evidence": "2" * 64, "python": "3" * 64}
    exp_sha = ex.digest(pkg / "experiment.py")
    MASKS = [(exp_sha, "<EXPERIMENT_SHA>"), (ex.fingerprint(dict(TOOLS, **{"experiment.py": exp_sha})), "<BUILD>")]
    got = {name: run_case(name, c) for name, c in cases().items()}
    if RECORD:
        base = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
        EXPECTED.write_text(json.dumps(dict(base_revision=base, cases=got), indent=1, sort_keys=True) + "\n",
                            encoding="utf-8", newline="\n")
        print("recorded %d cases at %s" % (len(got), base), flush=True)
    else:
        want = json.loads(EXPECTED.read_text(encoding="utf-8"))["cases"]
        bad = [n for n in sorted(set(want) | set(got)) if want.get(n) != got.get(n)]
        for n in bad:
            print("MISMATCH", n, json.dumps(dict(want=want.get(n), got=got.get(n)))[:2000], flush=True)
        assert not bad, bad
        print("runner replay: %d scripted runs byte-identical" % len(got), flush=True)
finally:
    shutil.rmtree(TMP, ignore_errors=True)
