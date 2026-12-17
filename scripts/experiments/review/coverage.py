"""MG-3647: intended-versus-actual coverage for Morph and experiment runs.

A record says, for one request, how many events were requested, applicable, changed, scored and accepted by lane,
section and field, whether the scored lead was changed (with its event ids), and why an untested request was not a test.
A receipt sets the lanes the parent plays in the touched sections against the lanes actually tested, and its summary
line says LEAD-NOT-TESTED when no tested request changed the lead. Receipts are evidence only: they change no score,
ranking, verdict or exit code.

    python -I coverage.py merge A.json B.json [...] --out ARM.json
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import review_evidence as ev  # noqa: E402  (canonical JSON and hashes through mg_evidence review-serve)

SCHEMA = "mg.coverage.receipt/1"
OUTCOMES = ("tested", "no-op", "refused", "empty-scope", "unsupported", "failed", "pending")
NAMES = {"start": "onset", "duration": "duration", "pitch": "pitch", "velocity": "velocity"}
NOT_FIELDS = {"lane", "section", "index", "group", "scope_sha256", "id"}


def field_of(key):
    """The field a supplied change key asks for; keys known only after applying (policy, select ...) are `other`."""
    if key in ("pitch", "octaves"):
        return "pitch"
    if key.startswith("start"):
        return "onset"
    if key.startswith("release") or key in ("duration", "end"):
        return "duration"
    if key.startswith("velocity") or key == "accent_from":
        return "velocity"
    return "other"


def requested(changes, lane, section):
    """{(lane, section, field): events} that a list of supplied changes asks for."""
    out = {}
    for change in changes:
        where = (change.get("lane", lane), change.get("section", section))
        for field in {field_of(k) for k in change if k not in NOT_FIELDS} or {"other"}:
            out[where + (field,)] = out.get(where + (field,), 0) + 1
    return out


def requested_replace(path):
    """A whole-lane replace asks for its notes per lane (section 0 = the whole lane) under the field `replace`."""
    doc = json.loads(Path(path).read_bytes())
    return {(lane["lane"], lane.get("section", 0), "replace"): len(lane.get("notes", [])) for lane in doc["lanes"]}


def actual(row, lead):
    """What the applied edit really did, from the review row's evidence blocks (empty for an unscored row)."""
    counts, ids, added, sections = {}, set(), 0, set()

    def bump(key, n=1):
        if n:
            counts[key] = counts.get(key, 0) + n
    for block in row.get("evidence") or []:
        lane, section = block["lane"], block["section"]
        changed = [e for e in block.get("events", []) if e.get("index") is not None and e.get("changed_fields")]
        for event in changed:
            for f in event["changed_fields"]:
                bump((lane, section, NAMES.get(f, f)))
        omitted = block.get("omissions", [])
        new = max(0, len(block.get("added", [])) - len(block.get("removed", [])))
        gone = max(len(omitted), len(block.get("removed", [])) - len(block.get("added", [])))
        bump((lane, section, "added"), new)
        bump((lane, section, "removed"), gone)
        if lane == lead and (changed or omitted or new or gone):
            ids.update(e["id"] for e in changed + omitted if e.get("id"))
            added += new
            sections.add(section)
    return dict(counts=sorted([*k, n] for k, n in counts.items()), lead_event_ids=sorted(ids), lead_added=added,
                lead_sections=sorted(sections))


def record(rid, asked, done=None, scored=False, accepted=False, outcome=None, reason=None):
    """One request record. `done` is actual() of the row; only an outcome of `tested` counts as a test."""
    done = done or actual({}, None)
    got = {tuple(c[:3]): c[3] for c in done["counts"]}
    if outcome is None:
        outcome = "tested" if scored and got else "no-op" if scored else "refused"
    if outcome != "tested":
        reason = reason or ("scored, but no event changed" if outcome == "no-op" else "not scored")
    assert outcome in OUTCOMES, outcome
    tested = outcome == "tested"
    rows = []
    for key in sorted(set(asked) | set(got), key=lambda k: (str(k[0]), k[1], k[2])):
        n = got.get(key, 0) if tested else 0
        rows.append(dict(lane=key[0], section=key[1], field=key[2], requested=asked.get(key, 0),
                         applicable=asked.get(key, 0) if scored else 0, changed=n, scored=n,
                         accepted=n if accepted else 0))
    lead = tested and bool(done["lead_event_ids"] or done["lead_added"])
    return dict(id=rid, outcome=outcome, reason=None if tested else reason,
                lanes=sorted({str(k[0]) for k in asked}), counts=rows, lead_changed=lead,
                lead_event_ids=done["lead_event_ids"] if lead else [], lead_added=done["lead_added"] if lead else 0,
                lead_sections=done["lead_sections"] if lead else [])


def expected(bin_dir, chart, dialect, sections):
    """The parent's playable lanes in the touched sections: every exported track with notes, extracted per section."""
    import score_audit
    exe = Path(bin_dir) / ("midigenesis.exe" if os.name == "nt" else "midigenesis")
    run = lambda *a: subprocess.run([str(exe), *map(str, a)], capture_output=True, timeout=60, stdin=subprocess.DEVNULL)
    sections = sorted(set(sections))
    with tempfile.TemporaryDirectory(prefix="mg-coverage-") as tmp:
        midi = Path(tmp) / "parent.mid"
        p = run("midi-export", chart, "--dialect", dialect, "--out", midi)
        if p.returncode:
            return dict(sections=sections, lanes=[dict(track="*", section=0, unknown="midi-export failed: " +
                        p.stderr.decode(errors="replace").strip()[-200:])], other_lanes=[])
        tracks = [t["name"] for t in score_audit.read_smf(midi.read_bytes())[1] if t["notes"]]
    lanes, other = [], []
    for track in tracks:
        found = False
        for s in sections:
            p = run("chart-extract", chart, "--dialect", dialect, "--track", track, "--section", s,
                    "--boundary-policy", "preserve")
            error = p.stderr.decode(errors="replace").strip()
            if p.returncode and "section notes" in error:
                continue
            found = True
            if p.returncode:
                lanes.append(dict(track=track, section=s, unknown=error[-200:]))
                continue
            request = json.loads(p.stdout)["request"]
            lanes.append(dict(lane=request["lane"], track=track, section=s, notes=len(request["notes"]),
                              locked=len(request["locked_notes"]), eligible=bool(request["notes"])))
        if not found:
            other.append(track)
    return dict(sections=sections, lanes=lanes, other_lanes=other)


def receipt(records, expect, lead, parent_sha256):
    """The run's (or merged arm's) receipt: expected lanes against tested lanes, status and summary line."""
    tested = [r for r in records if r["outcome"] == "tested"]
    changed = sorted({c["lane"] for r in tested for c in r["counts"] if c["changed"]})
    arm = "single-lane" if all(len(r["lanes"]) <= 1 for r in records) else "all-part"
    known = [e for e in expect["lanes"] if "lane" in e]
    eligible = sorted({e["lane"] for e in known if e["eligible"]})
    accounting = {}
    for lane in sorted({e["lane"] for e in known} | set(changed)):
        why = [r for r in records if r["outcome"] != "tested" and lane in r["lanes"]]
        if lane in changed:
            accounting[lane] = "tested"
        elif why:
            accounting[lane] = "untested: %s: %s" % (why[0]["outcome"], why[0]["reason"])
        else:
            accounting[lane] = "missing" if lane in eligible else "not eligible"
    for e in expect["lanes"]:
        if "unknown" in e:
            accounting["track " + e["track"]] = "unknown: " + e["unknown"]
    missing = [lane for lane, state in accounting.items() if state == "missing"]
    open_ = [r["id"] for r in records if r["outcome"] in ("pending", "failed")]
    unknown = any("unknown" in e for e in expect["lanes"])
    complete = records and not open_ and not unknown and not (arm == "single-lane" and missing)
    totals = {}
    for r in records:
        for c in r["counts"]:
            t = totals.setdefault((c["lane"], c["section"], c["field"]), dict(lane=c["lane"], section=c["section"],
                                  field=c["field"], requested=0, applicable=0, changed=0, scored=0, accepted=0))
            for k in ("requested", "applicable", "changed", "scored", "accepted"):
                t[k] += c[k]
    lead_ids = sorted({i for r in tested for i in r["lead_event_ids"]})
    lead_events = len(lead_ids) + sum(r["lead_added"] for r in tested)
    status = "COMPLETE" if complete else "INCOMPLETE"
    untested = [dict(id=r["id"], outcome=r["outcome"], reason=r["reason"]) for r in records if r["outcome"] != "tested"]
    summary = "COVERAGE %s %s: tested %d/%d eligible lanes (%s); untested %d; missing %s" % (
        arm, status, len(set(changed) & set(eligible)), len(eligible), ", ".join(changed) or "none", len(untested),
        ", ".join(missing) or "none")
    summary += "; lead %s tested (%d events)" % (lead, lead_events) if lead_events else "; LEAD-NOT-TESTED " + str(lead)
    body = dict(schema=SCHEMA, parent_sha256=parent_sha256, lead=lead, arm=arm, sections=expect["sections"],
                expected=expect["lanes"], other_lanes=expect["other_lanes"], tested_lanes=sorted(set(changed) & set(eligible)),
                changed_lanes=changed, accounting=accounting, untested=untested, open=open_,
                requests={o: sum(r["outcome"] == o for r in records) for o in OUTCOMES},
                totals=[totals[k] for k in sorted(totals, key=lambda k: (str(k[0]), k[1], k[2]))],
                lead_tested=bool(lead_events), lead_event_ids=lead_ids, status=status, summary=summary,
                records=records)
    return dict(body, sha256=ev.fingerprint(body))


def merge(receipts, names=None):
    """One arm receipt from runs of the same parent and lead; record ids are prefixed with the run name."""
    names = names or ["run%d" % i for i in range(1, len(receipts) + 1)]
    ev.require(receipts and len({(r["parent_sha256"], r["lead"]) for r in receipts}) == 1,
               "merge needs receipts of one parent chart and one lead")
    lanes = {}
    for r in receipts:
        for e in r["expected"]:
            lanes.setdefault((e["track"], e["section"]), e)
    seen = {e["track"] for e in lanes.values()}
    expect = dict(sections=sorted({s for r in receipts for s in r["sections"]}),
                  lanes=[lanes[k] for k in sorted(lanes)],
                  other_lanes=sorted({t for r in receipts for t in r["other_lanes"]} - seen))
    records = [dict(x, id=name + "/" + x["id"]) for name, r in zip(names, receipts) for x in r["records"]]
    return receipt(records, expect, receipts[0]["lead"], receipts[0]["parent_sha256"])


def write(path, data):
    Path(ev.safe(path)).write_text(ev.canonical(data, "indent1") + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    m = sub.add_parser("merge", help="merge single-lane receipts of one parent and lead into one arm receipt")
    m.add_argument("receipts", nargs="+", type=Path)
    m.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    try:
        data = [json.loads(ev.safe(p).read_bytes()) for p in args.receipts]
        ev.require(all(d.get("schema") == SCHEMA for d in data), "expected %s receipts" % SCHEMA)
        merged = merge(data, [p.stem for p in args.receipts])
        write(args.out, merged)
    except (ValueError, OSError, KeyError) as error:
        print(json.dumps(dict(error=str(error))), file=sys.stderr)
        return 2
    print(merged["summary"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
