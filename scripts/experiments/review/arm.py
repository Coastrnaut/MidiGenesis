"""MG-3651: run a declared experiment arm (one plan template over a list of titles or steps) end to end.

An arm is a group of experiment runs read together: one identity (where the material came from: route, prompt-sheet
version, prototype), one plan template, the items (titles or steps: each overrides the template's reference or choices),
the eligible lanes and the settings. Each item is an ordinary experiment in items/<id>/run-<attempt>. Its record is
written before its line is printed. The arm receipt merges the items' coverage receipts (MG-3647) per parent chart and
lead and reads INCOMPLETE until every item is finished and every declared lane is accounted for. Arms never pool: the
workspace pins the declaration, and receipts of two arms merge only when their labels match. Experiment arms are
offline: no provider is called, so nothing is ever resent. (The song factory's "arm label", route x prompt sheet, is
MG-3656's; songs from two factory labels are two experiment arms here.)

MG-3679: after the items the arm runs its declared controls (`unchanged`: the parent chart exported again; `same_seed`:
the item's plan run again in controls/; 3 of each by default), never as item attempts, and writes envelope.json (the
common arm evidence envelope, treatment morph) through `midigenesis envelope write`. A study purpose needs
study.protocol_sha256 and study.pin_lock_sha256 (study.unpinned).

    midigenesis experiment arm ARM.json --workspace DIR [--rerun ITEM] [--max-wait S]
    midigenesis experiment arm --status --workspace DIR
    midigenesis experiment arm merge A.json B.json --out OUT.json
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import coverage as cov  # noqa: E402
import experiment as ex  # noqa: E402
from review_queue import atomic, digest, load, safe, require, fingerprint, HERE  # noqa: E402
from review_evidence import bytes_hash  # noqa: E402  (hashing runs in mg_evidence review-serve, MG-3618)

SCHEMA = "mg.experiment.arm/1"
RECEIPT = "mg.experiment.arm_receipt/1"
ITEM_ID = re.compile("[a-zA-Z0-9_-]{1,40}")
REFERENCE_KEYS = {"source", "midi", "lane", "section", "lead", "lead_section"}
FINISHED = ("authorized choices exhausted", "conditional ceiling")  # experiment stops that end an item


def refuse(code, message):
    raise ValueError(code + ": " + message)


def check(arm):
    """The declaration's shape (FR-002). Refusal code arm.declaration."""
    def need(ok, message):
        if not ok:
            refuse("arm.declaration", message)
    need(isinstance(arm, dict) and arm.get("schema") == SCHEMA, "expected schema " + SCHEMA)
    need(set(arm) <= {"schema", "identity", "template", "items", "lanes", "settings", "controls", "purpose", "study"},
         "unknown field")
    who = arm.get("identity")
    need(isinstance(who, dict) and set(who) <= {"route", "sheet", "prototype", "note"} | set(CALL), "identity needs route, sheet, prototype")
    need(who.get("route") in ("offline", "cli", "api"), "identity.route is offline, cli or api")
    need(all(isinstance(who.get(k), str) and who[k] for k in ("sheet", "prototype")), "identity.sheet and prototype are text")
    for key, ok in CALL.items():  # owner decision 200 parity rows 52, 57, 60: call settings belong to the arm
        need(key not in who or ok(who[key]), "identity." + key + " is not valid")
    need(isinstance(arm.get("template"), dict) and arm["template"].get("schema") == "mg.experiment/1",
         "template is one mg.experiment/1 plan")
    items = arm.get("items")
    need(isinstance(items, list) and 1 <= len(items) <= 256, "1..256 items")
    seen = set()
    for item in items:
        need(isinstance(item, dict) and set(item) <= {"id", "title", "reference", "choices"}, "unknown item field")
        need(isinstance(item.get("id"), str) and ITEM_ID.fullmatch(item["id"]) and item["id"] not in seen,
             "item ids are 1..40 letters, digits, _ or -, and unique")
        seen.add(item["id"])
        need(set(item.get("reference", {})) <= REFERENCE_KEYS, "an item may override only " + ", ".join(sorted(REFERENCE_KEYS)))
        need(isinstance(item.get("choices", []), list), "item choices is a list")
    need(isinstance(arm.get("lanes", []), list) and all(isinstance(x, str) for x in arm.get("lanes", [])), "lanes are names")
    s = arm.get("settings", {})
    need(isinstance(s, dict) and set(s) <= {"workers", "seconds", "max_wait", "cap"}, "unknown setting")
    need(all(type(s[k]) is int and s[k] >= 1 for k in ("workers", "seconds", "cap") if k in s), "workers, seconds and cap are >= 1")
    need(type(s.get("max_wait", 0)) in (int, float) and 0 <= s.get("max_wait", 0) <= 86400, "max_wait is 0..86400")
    for c in arm.get("controls", []):  # MG-3679: declared controls, never attempts
        need(isinstance(c, dict) and set(c) <= {"kind", "item", "repeats"} and c.get("kind") in CONTROL_KINDS
             and c.get("item") in seen and type(c.get("repeats", 3)) is int and 1 <= c.get("repeats", 3) <= 10,
             "controls are {kind unchanged|same_seed, item, repeats 1..10}")
    need(arm.get("purpose", "exploratory") in ("study", "pilot", "smoke", "dev", "exploratory"),
         "purpose is study, pilot, smoke, dev or exploratory")
    hexes = [arm.get("study", {}).get(k, "") for k in ("protocol_sha256", "pin_lock_sha256")]
    if arm.get("purpose") == "study" and not all(isinstance(h, str) and re.fullmatch("[0-9a-f]{64}", h) for h in hexes):
        refuse("study.unpinned", "a study needs study.protocol_sha256 and study.pin_lock_sha256")
    need("study" not in arm or arm.get("purpose") == "study" and set(arm["study"]) == {"protocol_sha256", "pin_lock_sha256"},
         "study names protocol_sha256 and pin_lock_sha256 of a study purpose")
    return arm


# The call settings of material made by a route (parity rows 52, 57, 60): part of the identity, so a cell made with
# another output ceiling, time limit, model or effort is another arm (arm.mixed), and every attempt records them.
CALL = {"model": lambda v: isinstance(v, str) and v.startswith("claude-"),
        "effort": lambda v: v in ("low", "medium", "high", "xhigh", "max"),
        "output_ceiling": lambda v: type(v) is int and 1 <= v <= 128000,
        "wall_limit_s": lambda v: type(v) is int and 1 <= v <= 86400}


CONTROL_KINDS = ("unchanged", "same_seed")


def label(identity):
    return fingerprint(identity)


def item_plan(arm, item):
    """The template plus one item's overrides."""
    plan = json.loads(json.dumps(arm["template"]))
    plan["reference"] = dict(plan["reference"], **item.get("reference", {}))
    if "choices" in item:
        plan["choices"] = item["choices"]
    return plan


def pin(root, arm):
    """Pins the declaration on first use; any later difference is arm.mixed (FR-003)."""
    pinned = dict(schema="mg.experiment.arm_pin/1", label=label(arm["identity"]), declaration=fingerprint(arm),
                  identity=arm["identity"])
    path = root / "arm.json"
    if not path.exists():
        if root.exists() and any(root.iterdir()):
            refuse("arm.workspace", "use a new folder or the arm's own workspace")
        root.mkdir(parents=True, exist_ok=True)
        (root / "items").mkdir()
        atomic(path, pinned)
    if load(path) != pinned:
        refuse("arm.mixed", "this workspace belongs to another arm declaration; arms never pool")
    return pinned


def record_of(root, item_id):
    path = root / "items" / item_id / "item.json"
    return load(path) if path.exists() else None


def state_of(rec):
    return rec["attempts"][-1]["state"] if rec else "pending"


def run_item(root, arm, item, base, attempt, settings, max_wait):
    """One attempt of one item; the record is written before the run starts and again before anything is printed."""
    folder = root / "items" / item["id"]
    folder.mkdir(exist_ok=True)
    rec = record_of(root, item["id"]) or dict(id=item["id"], title=item.get("title", ""), attempts=[])
    plan = item_plan(arm, item)
    if not rec["attempts"] or rec["attempts"][-1]["attempt"] != attempt:
        call = {k: arm["identity"][k] for k in CALL if k in arm["identity"]}
        rec["attempts"].append(dict(attempt=attempt, state="started", started_at=time.time(), plan=fingerprint(plan), call=call))
        atomic(folder / "item.json", rec)
    now = rec["attempts"][-1]
    try:
        result = ex.run(plan, base, folder / ("run-%d" % attempt), settings.get("workers"), settings.get("seconds"),
                        max_wait=max_wait)
        stop = result["stop"]
        now.update(stop=stop, result_sha256=fingerprint(result), receipt_sha256=result.get("coverage", {}).get("sha256"),
                   state="finished" if stop in FINISHED else "started")
    except Exception as error:  # the item failed; the arm goes on and the receipt stays INCOMPLETE
        now.update(state="failed", stop="error", reason=str(error))
    now["ended_at"] = time.time()
    atomic(folder / "item.json", rec)
    return now


def build_receipt(pinned, arm_lanes, items, stop):
    """items: [(name, record or None, receipt or None)]. COMPLETE only with every item finished, every group COMPLETE
    and every declared lane accounted for (FR-006)."""
    groups = {}
    for name, rec, receipt in items:
        if state_of(rec) == "finished" and receipt:
            groups.setdefault((receipt["parent_sha256"], receipt["lead"]), []).append((name, receipt))
    merged = []
    for (parent, lead), members in sorted(groups.items()):
        m = cov.merge([r for _, r in members], [n for n, _ in members])
        merged.append(dict(parent_sha256=parent, lead=lead, items=[n for n, _ in members], status=m["status"],
                           summary=m["summary"], accounting=m["accounting"], sha256=m["sha256"]))
    lanes = {}
    for lane in arm_lanes:
        states = [g["accounting"][lane] for g in merged if lane in g["accounting"]]
        good = [s for s in states if s != "missing"]
        lanes[lane] = "tested" if "tested" in good else (good[0] if good else "missing")
    rows = [dict(id=name, state=state_of(rec), attempt=rec["attempts"][-1]["attempt"] if rec else 0,
                 stop=rec["attempts"][-1].get("stop") if rec else None) for name, rec, _ in items]
    open_ = [r["id"] for r in rows if r["state"] != "finished"]
    missing = [lane for lane, s in lanes.items() if s == "missing"]
    complete = not open_ and not missing and all(g["status"] == "COMPLETE" for g in merged)
    status = "COMPLETE" if complete else "INCOMPLETE"
    summary = "ARM %s %s: %d/%d items finished; open %s; lanes missing %s; groups %s" % (
        pinned["label"][:12], status, len(rows) - len(open_), len(rows), ", ".join(open_) or "none",
        ", ".join(missing) or "none", "; ".join(g["status"] for g in merged) or "none")
    body = dict(schema=RECEIPT, label=pinned["label"], identity=pinned["identity"], items=rows, groups=merged,
                lanes=lanes, status=status, stop=stop, summary=summary)
    return dict(body, sha256=fingerprint(body))


def receipt_of(root, arm_lanes, names, stop, prefix=""):
    items = []
    for name in names:
        rec = record_of(root, name)
        rc = None
        if state_of(rec) == "finished":
            path = root / "items" / name / ("run-%d" % rec["attempts"][-1]["attempt"]) / "coverage.json"
            rc = load(path, 64 << 20) if path.exists() else None
        items.append((prefix + name, rec, rc))
    return items


def run_arm(arm, base, root, rerun=None, max_wait=None):
    """FR-001, FR-008..FR-010. Returns the arm receipt (also written to arm-receipt.json)."""
    check(arm)
    root = safe(root)
    pinned = pin(root, arm)
    settings = arm.get("settings", {})
    max_wait = settings.get("max_wait", ex.MAX_WAIT) if max_wait is None else max_wait
    names = [i["id"] for i in arm["items"]]
    if rerun is not None:
        require(rerun in names, "unknown item " + rerun)
        require(state_of(record_of(root, rerun)) in ("finished", "failed"), "--rerun is for a finished or failed item")
    pressure, started, stop = ex.q.Pressure(), 0, "done"
    for item in arm["items"]:
        rec = record_of(root, item["id"])
        state = state_of(rec)
        if item["id"] == rerun:
            attempt = rec["attempts"][-1]["attempt"] + 1
        elif state in ("finished", "failed"):
            continue
        else:
            attempt = rec["attempts"][-1]["attempt"] if rec else 1   # a started item resumes in its own workspace
        if "cap" in settings and started >= settings["cap"]:
            stop = "cap"
            break
        why, _ = ex.wait_for_capacity(root, pressure, max_wait)
        if why:
            stop = ex.STOPS[why]
            break
        started += 1
        now = run_item(root, arm, item, base, attempt, settings, max_wait)
        print(json.dumps(dict(item=item["id"], attempt=attempt, state=now["state"], stop=now.get("stop")),
                         allow_nan=False), flush=True)
        if now.get("stop") in ex.STOPS.values():
            stop = now["stop"]
            break
    build = this_build()
    controls = run_controls(root, arm, base, settings, max_wait, build) if stop == "done" else []
    receipt = build_receipt(pinned, arm.get("lanes", []), receipt_of(root, arm.get("lanes", []), names, stop), stop)
    atomic(root / "arm-receipt.json", receipt)
    write_envelope(root, arm, base, pinned, receipt, controls, build)
    return receipt


def tool(*args):
    p = subprocess.run([str(HERE / "midigenesis.exe"), *args], capture_output=True, text=True, timeout=900)
    return p.returncode, p.stdout, p.stderr


def outputs(result):
    """The sha256 of each verified MIDI file of an experiment result, sorted."""
    return sorted({v["midi_sha256"] for v in result.get("verified", []) if v.get("midi_sha256")})


def run_controls(root, arm, base, settings, max_wait, build):
    """MG-3679: the declared controls, each in controls/<kind>-<item>-<n> and recorded in its control.json (resumable)."""
    rows = []
    items = {i["id"]: i for i in arm["items"]}
    for c in arm.get("controls", []):
        plan = item_plan(arm, items[c["item"]])
        ref = plan["reference"]
        for n in range(1, c.get("repeats", 3) + 1):
            folder = root / "controls" / ("%s-%s-%d" % (c["kind"], c["item"], n))
            if not (folder / "control.json").exists():
                folder.mkdir(parents=True, exist_ok=True)
                if c["kind"] == "unchanged":   # the parent, exported again by this build
                    rc, _, err = tool("midi-export", str(base / ref["source"]["path"]), "--dialect", ref.get("dialect", "funk"),
                                      "--out", str(folder / "parent.mid"))
                    require(rc == 0, "control export failed: " + err[:300])
                    out = digest(folder / "parent.mid")
                else:                          # the item's plan again, in its own workspace
                    result = ex.run(plan, base, folder / "run", settings.get("workers"), settings.get("seconds"), max_wait=max_wait)
                    out = bytes_hash("\n".join(outputs(result)).encode())
                row = dict(kind=c["kind"], fixture=ref["source"]["sha256"], build=build["id"], repeat=n, output_sha256=out)
                if c["kind"] == "unchanged":   # amendment 001: the bytes the re-export must reproduce
                    row["input_sha256"] = ref.get("midi", {}).get("sha256", "")
                atomic(folder / "control.json", row)
            rows.append(load(folder / "control.json"))
    return rows


def write_envelope(root, arm, base, pinned, receipt, controls, build):
    """MG-3679: the arm's envelope draft (facts and hashes only), completed and checked by `midigenesis envelope write`."""
    who, ref = arm["identity"], arm["template"]["reference"]
    cells, outcomes = [], []
    for item in arm["items"]:
        plan = item_plan(arm, item)
        cells.append(dict(cell=item["id"], title=item.get("title", ""), parent_sha256=plan["reference"]["source"]["sha256"]))
        rec = record_of(root, item["id"])
        state, last = state_of(rec), rec["attempts"][-1] if rec else {}
        out = []
        if state == "finished":
            out = outputs(load(root / "items" / item["id"] / ("run-%d" % last["attempt"]) / "result.json", 64 << 20))
        outcomes.append(dict(cell=item["id"], state=dict(finished="delivered", failed="failed").get(state, "pending"),
                             code="arm.item_failed" if state == "failed" else "", reason=last.get("reason", "")[:300],
                             attempt=last.get("attempt", 0), output_sha256=out, alias_of=""))
    dialect = ref.get("dialect", "unknown")
    draft = dict(driver="experiment_arm", treatment="morph", purpose=arm.get("purpose", "exploratory"), study=arm.get("study"),
                 label=dict(dialect=dialect if dialect in ("funk", "industrial") else "unknown", route=who["route"],
                            model=who.get("model", ""), cli_version="", effort=who.get("effort", ""), flags="",
                            format_version=who["sheet"], judge_version="none", brief_pool_sha256=fingerprint(arm["items"])),
                 cells=cells, outcomes=outcomes, scope=dict(arm_label=pinned["label"], lanes=arm.get("lanes", [])),
                 parameters=dict(settings=arm.get("settings", {}), declaration_sha256=pinned["declaration"]),
                 builds=dict(made=build, scored=build), controls=controls,
                 coverage=dict(state=receipt["status"], receipt_sha256=receipt["sha256"]),
                 verdict=dict(value=receipt["summary"], reasons=[]))
    atomic(root / "envelope-draft.json", draft)
    rc, _, err = tool("envelope", "write", "--draft", str(root / "envelope-draft.json"), "--dir", str(root))
    if rc == 2:
        refuse("arm.envelope", err.strip()[:500])
    return load(root / "envelope.json", 64 << 20)


def this_build():
    rc, out, err = tool("--version", "--json")
    require(rc == 0, "midigenesis --version failed: " + err[:200])
    v = json.loads(out)
    return dict(id=v["engineVersion"] + "@" + v["sourceCommit"], program_sha256=digest(HERE / "midigenesis.exe"))


def merge_receipts(receipts, names):
    """Two workspaces of one arm (FR-007): same label only."""
    if len({r["label"] for r in receipts}) != 1:
        refuse("arm.mixed", "receipts of different arms never merge")
    rows = [dict(r_, id=n + "/" + r_["id"]) for n, r in zip(names, receipts) for r_ in r["items"]]
    open_ = [r["id"] for r in rows if r["state"] != "finished"]
    groups = [dict(g, items=[n + "/" + i for i in g["items"]]) for n, r in zip(names, receipts) for g in r["groups"]]
    lanes = {}
    for r in receipts:
        for lane, s in r["lanes"].items():
            lanes[lane] = s if lanes.get(lane, "missing") == "missing" else lanes[lane]
    missing = [lane for lane, s in lanes.items() if s == "missing"]
    status = "COMPLETE" if not open_ and not missing and all(g["status"] == "COMPLETE" for g in groups) else "INCOMPLETE"
    body = dict(schema=RECEIPT, label=receipts[0]["label"], identity=receipts[0]["identity"], items=rows, groups=groups,
                lanes=lanes, status=status, stop="merged",
                summary="ARM %s %s: %d/%d items finished (merged %s)" % (receipts[0]["label"][:12], status,
                                                                         len(rows) - len(open_), len(rows), ", ".join(names)))
    return dict(body, sha256=fingerprint(body))


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    try:
        if argv[:1] == ["merge"]:
            p = argparse.ArgumentParser(prog="midigenesis experiment arm merge")
            p.add_argument("receipts", nargs="+", type=Path)
            p.add_argument("--out", type=Path, required=True)
            a = p.parse_args(argv[1:])
            out = merge_receipts([load(safe(r), 64 << 20) for r in a.receipts], [r.parent.name for r in a.receipts])
            atomic(safe(a.out), out)
        else:
            p = argparse.ArgumentParser(prog="midigenesis experiment arm", description=__doc__.splitlines()[0])
            p.add_argument("arm", type=Path, nargs="?")
            p.add_argument("--workspace", type=Path, required=True)
            p.add_argument("--status", action="store_true")
            p.add_argument("--rerun", metavar="ITEM")
            p.add_argument("--max-wait", type=float)
            a = p.parse_args(argv)
            root = safe(a.workspace)
            if a.status:
                require((root / "arm-receipt.json").exists(), "arm.workspace: no arm receipt in this workspace")
                out = load(root / "arm-receipt.json", 64 << 20)
            else:
                require(a.arm is not None, "expected an arm declaration")
                path = safe(a.arm)
                out = run_arm(load(path, 48 << 20), path.parent, root, a.rerun, a.max_wait)
    except (ValueError, OSError, KeyError) as error:
        print(json.dumps(dict(error=str(error))), file=sys.stderr)
        return 2
    print(out["summary"], flush=True)
    return 0 if all(i["state"] == "finished" for i in out["items"]) else 3


if __name__ == "__main__":
    sys.exit(main())
