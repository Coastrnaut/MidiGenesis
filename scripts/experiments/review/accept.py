"""MG-3628 (F19): independent acceptance of one proposed chart pair, in its own process, from files on disk.

  python -I accept.py CONTRACT.json --bin-dir DIR [--keymap KIT.json [--receipts DIR] [--setup SETUP.json]
                    [--studio EXE]] [--silent-report-only]

CONTRACT (mg.accept.contract/1) names the title, profile, dialect, lead lane, and three pinned pairs: final, parent
(the immediate step) and original (the trusted O), each {"source": {path, sha256}, "midi": {path, sha256}}. Optional:
parent "spans" (1-based [first, last] source lines the step was allowed to change) and "recorded" {chart, midi}
(the proposing run's scores, compared, never used), and "chain": the pinned pairs (each {"id", "source", "midi"})
of the steps between O and the parent in real parent-chain order (from the step records, never by step number);
final and parent may carry their step "id". With --revoked TSV (Music's ledger/revoked.tsv, first column the step id)
a listed step on the chain is refused (chain_revoked).
Every step from O to the final pair must beat its own parent by more than 1e-9 on CHART and MIDI
(chain_not_improving), pass the hard gate (chain_gate_false) and keep O's full analyze --all term set
(chain_terms_differ; on an intermediate step this is reported with exempt_134, never blocking, ruling 134: only the
final set must equal O's). The silent-key check carries note identities along the same chain. Paths are
relative to the contract file.

Verdicts: "error" (a missing, unreadable or stale input, or a reader failure), "pending" (everything else passes but
an MG-3608 receipt or probe is missing: a newly silent, unprobed or unresolved note under decision 140, or a note
shorter than O's lane minimum by more than 1 tick under decision 141),
"inconclusive" (verified inputs but
not comparable: lost or gained terms, a different lead, a failed hard gate, changed chunks, bytes outside the recorded
spans; decision 171: added or removed notes and source lines are allowed, attack counts are reported only, and added or
removed lines are aligned against the spans), "retained reference" (comparable but a threshold or a gain fails, or the RG7 register guard:
a non-drum lane, codes 01-07 exempt, with a note outside O's lane [min-7, max+7] or a median shift above 7
semitones; codes register_out_of_range, register_median_shift; and decision 154's sound rules against O, each
blocking unless its --<rule>-report-only switch is given: HD1 harmony_same_interval, pcset30 harmony_pcset,
bass_line bass_snap/bass_line_changed, legato legato_stretch on lanes 10, 11, 13 and 17-20, held_ratio legato_ratio
over 1.25x O's held duration) and "strict pass". Sound is a separate decision: "not_required", or "pending" when a note falls below the parent's or
O's lane minimum (needs an MG-3608 receipt; owner decisions 108 and 110). Hooks are not judged (decision 136).
E1 (owner decision 160, MG-3640): the scorer's CHART term melody.interval_entropy (the normalised lead interval
entropy: top note per onset, rests skipped, unsigned semitones in 13 bins 0..11 and 12+, bits / log2 13), read from the
suggest output, is reported against O on every verdict with its bits beside it. It blocks (retained reference, e1_entropy_drop) when the
normalised value falls more than 0.2 below O's, only for a NEW step: one not in the built-in list of the eight strict steps of decision 154 or in
--grandfathered FILE (one step id per line, # comments), and not registered at or before E1_SINCE by Music's step.json
beside the final MIDI (matched by MIDI hash and step id). With no usable record the step counts as new.
--e1-report-only keeps it a report. The stamp gains +E1 when E1 is in blocking mode.
Every verdict carries rule_hashes beside the stamp: the sha256 of accept.py and review_evidence.py and, per rule, its
functions, whether it ran and blocked, and the sha256 of its functions' source, so a replay shows which rules ran.
With --hookmap (Music's frozen hookmaps/maps/<id>.json, decision 161) the verdict reports hook survival 0..1 of O's
hook occurrences in the final lead, labelled "lead/hook replaced" at 0 (decision 163); report only, never a cause.
Exit code 0 for strict pass, 3 for any other verdict, 2 for a usage error.
"""
import argparse
from datetime import datetime
import difflib
import inspect
import json
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import review_evidence as ev   # noqa: E402
import score_audit as sa       # noqa: E402

GOAL, FLOOR = 0.90, 1e-9
RULES_STAMP = "128-142+RG7+HD1"   # decision 154; F20-F24 credit refuses a verdict whose rules_stamp is missing or different
# E1 (decision 160): steps registered after this instant are new; the eight strict steps below are grandfathered.
E1_SINCE = "2026-12-17T17:00:00Z"
UTC_FORMAT = "%Y-%m-%dT%H:%M:%SZ"
SHORT_LEAD = 24   # decision 168: fewer moving (non-zero) lead intervals than this on either side flags e1_short_lead
GRANDFATHERED = ("057-s005", "075-s003", "076-s008", "103-s006", "133-s018", "137-s025", "148-s006", "169-s004")


class Error(Exception):
    pass


def sha(path):
    return ev.file_hash(path)


def pinned(folder, pair, name):
    out = {}
    for part in ("source", "midi"):
        ref = (pair or {}).get(part)
        if not isinstance(ref, dict) or not {"path", "sha256"} <= set(ref):
            raise Error("%s %s needs path and sha256" % (name, part))
        path = (folder / ref["path"]).resolve()
        if not path.is_file():
            raise Error("%s %s missing: %s" % (name, part, path.name))
        if sha(path) != ref["sha256"]:
            raise Error("%s %s does not match its recorded sha256" % (name, part))
        out[part] = path
    return out


def run(exe, args):
    p = subprocess.run([str(exe)] + [str(a) for a in args], capture_output=True, timeout=300, stdin=subprocess.DEVNULL)
    if p.returncode != 0:
        raise Error("reader failed: " + (p.stdout + p.stderr).decode(errors="replace")[:300])
    return p.stdout.decode()


def suggest(exe, c, pair):
    return json.loads(run(exe, ["suggest", pair["source"], "--reference-midi", pair["midi"],
                                "--source-sha256", sha(pair["source"]), "--midi-sha256", sha(pair["midi"]),
                                "--dialect", c["dialect"], "--weights", c["weights"], "--lead", c["lead"], "--json"]))


def analyze_known(exe, c, midi, track, moves=None):
    """The full analyze --all known set (ruling 134): every metric with unknown == false. With a dict `moves`, also
    store moves["scorer"]: the scorer's count of moving (non-zero) lead intervals, from melody.stepwise_ratio's
    explanation "S steps of N moves", or None when the scorer reports it unknown (decision 168)."""
    out = run(exe, ["analyze", midi, "--weights", c["weights"], "--all", "--melody-track", track])
    doc = json.loads(out[out.index("{"):])
    known = set()

    def walk(x, key=""):
        if isinstance(x, dict):
            if "unknown" in x and "value" in x:
                if not x["unknown"]:
                    known.add(key)
                if key == "melody.stepwise_ratio" and moves is not None and not x["unknown"]:
                    words = str(x.get("explanation", "")).split()
                    if len(words) >= 5 and words[1:3] == ["steps", "of"] and words[4] == "moves" and words[3].isdigit():
                        moves["scorer"] = int(words[3])
                return
            for k, v in x.items():
                walk(v, k)
        elif isinstance(x, list):
            for v in x:
                walk(v, key)
    walk(doc)
    return known


def moving_intervals(midi, track):
    """Fallback when the scorer reports no count: non-zero intervals of the lead's top line (highest key per onset,
    rests skipped), the extraction of src/analysis/metric_interval.cpp melodyNotes on the scorer's lead track."""
    top = {}
    for e in ev.note_events(midi.read_bytes()):
        if e["track_name"] == track:
            top[e["onset"]] = max(top.get(e["onset"], -1), e["pitch"])
    line = [top[t] for t in sorted(top)]
    return sum(a != b for a, b in zip(line, line[1:]))


def bars(raw):
    """Bars in the file: its last note end measured in its time signatures (4/4 when none)."""
    ppq, tracks, meters = sa.read_smf(raw)
    end = max((n[1] for t in tracks for n in t["notes"]), default=0)
    meters = sorted(meters) or [(0, 4, 4)]
    if meters[0][0] > 0:
        meters.insert(0, (0, 4, 4))
    total = 0.0
    for (t0, num, den), nxt in zip(meters, meters[1:] + [(max(end, meters[-1][0]), 0, 0)]):
        if t0 >= end:
            break
        total += (min(nxt[0], end) - t0) / (ppq * 4 * num / den)
    return total


def lane_counts(final_raw, o_raw, final_notes, o_notes):
    """Report only (decision 171): per lane against O, note counts, their delta and the notes-per-bar delta."""
    bf, bo = bars(final_raw), bars(o_raw)
    out = {}
    for lane in sorted(set(final_notes) | set(o_notes)):
        nf, no = len(final_notes.get(lane, [])), len(o_notes.get(lane, []))
        df, do = (nf / bf if bf else None), (no / bo if bo else None)
        out[lane] = dict(o=no, cand=nf, delta=nf - no, density_o=do, density_cand=df,
                         density_delta=None if df is None or do is None else df - do)
    return dict(lanes=out, bars=dict(o=bo, cand=bf), note="decision 171: report only; never affects a verdict")


def lanes(midi):
    raw = midi.read_bytes()
    chunks, i = [], 14
    while i + 8 <= len(raw):
        chunks.append(raw[i:i + 4].decode("latin-1"))
        i += 8 + int.from_bytes(raw[i + 4:i + 8], "big")
    return {t["name"]: t["notes"] for t in sa.read_smf(raw)[1]}, chunks


def source_bytes(final, parent, spans):
    a, b = parent.read_bytes(), final.read_bytes()
    shape = lambda x: dict(crlf=x.count(b"\r\n"), bom=x[:3] == b"\xef\xbb\xbf")
    out = dict(line_endings_equal=shape(a)["bom"] == shape(b)["bom"] and (shape(a)["crlf"] > 0) == (shape(b)["crlf"] > 0))
    la, lb = a.split(b"\n"), b.split(b"\n")
    changed = [i + 1 for i, (x, y) in enumerate(zip(la, lb)) if x != y]
    out.update(line_counts=[len(la), len(lb)], changed_lines=len(changed),
               comment_only=sum(1 for i in changed if la[i - 1].lstrip().startswith(b"#")
                                and lb[i - 1].lstrip().startswith(b"#")))
    inside = lambda n: any(lo <= n <= hi for lo, hi in spans)
    if spans is not None and len(la) == len(lb):
        out["outside_spans"] = [n for n in changed if not inside(n) and not lb[n - 1].lstrip().startswith(b"#")]
    elif spans is not None:
        # Decision 171: added or removed lines are aligned (difflib) instead of refused; every inserted, removed or
        # replaced block must touch the recorded spans in the parent's numbering (an insertion sits between parent
        # lines i and i+1); blocks of comment lines only never count.
        out["outside_spans"], blocks = [], difflib.SequenceMatcher(None, la, lb, autojunk=False).get_opcodes()
        for op, i1, i2, j1, j2 in blocks:
            if op == "equal":
                continue
            lines = la[i1:i2] + lb[j1:j2]
            if all(x.lstrip().startswith(b"#") for x in lines):
                continue
            where = list(range(i1 + 1, i2 + 1)) if i2 > i1 else [i1, i1 + 1]
            if not any(inside(n) for n in where):
                out["outside_spans"].append(where[0])
        out["aligned"] = dict(method="difflib", blocks=sum(op != "equal" for op, *_ in blocks))
    return out


def registration(final, midi_path, listed=()):
    """E1 scope of the final step (MG-3640 FR-3): the built-in list or --grandfathered first, then Music's step.json
    beside the final MIDI (same MIDI hash and, when the contract names one, the same step id), else new."""
    row = dict(step=final.get("id"), status="new", source="default_new", utc=None, since=E1_SINCE)
    record, note = None, "no step.json beside the final MIDI"
    path = midi_path.parent / "step.json"
    if path.is_file():
        try:
            record = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            record, note = None, "step.json unreadable"
        if record is not None and (not isinstance(record, dict) or record.get("midi_sha256") != sha(midi_path)
                                   or (row["step"] and record.get("step") != row["step"])):
            record, note = None, "step.json does not match the final pair"
    if record:
        row["step"] = row["step"] or record.get("step")
    if row["step"] in GRANDFATHERED:
        return dict(row, status="grandfathered", source="builtin_list")
    if row["step"] in listed:
        return dict(row, status="grandfathered", source="grandfathered_file")
    if record is None:
        return dict(row, note=note)
    try:
        when = datetime.strptime(record.get("utc"), UTC_FORMAT)
    except (TypeError, ValueError):
        return dict(row, note="step.json utc missing or malformed")
    old = when <= datetime.strptime(E1_SINCE, UTC_FORMAT)
    return dict(row, utc=record["utc"], status="grandfathered" if old else "new", source="step_record")


def rule_modes(keymap=None, silent_report_only=False, revoked=None, register=None, harmony=None, legato=None,
               e1_blocking=None, hookmap=None):
    """Rule id -> (enabled, blocking mode) for the rule_hashes block."""
    reg = dict(ev.REGISTER_RULE, **(register or {}))
    hd = dict(ev.HARMONY_RULE, **(harmony or {}))
    lg = dict(ev.LEGATO_RULE, **(legato or {}))
    return {"128-142": (True, True), "RG7": (True, not reg["report_only"]), "HD1": (True, not hd["report_only"]),
            "pcset30": (True, not hd["pcset30_report_only"]), "bass_line": (True, not hd["bass_line_report_only"]),
            "legato": (True, not lg["stretch_report_only"]), "held_ratio": (True, not lg["ratio_report_only"]),
            "E1": (True, e1_blocking), "silent_140": (keymap is not None, keymap is not None and not silent_report_only),
            "lengths_141": (True, not silent_report_only), "chain_revoked": (bool(revoked), bool(revoked)),
            "hook_161": (hookmap is not None, False)}


def accept(contract_path, bin_dir, keymap=None, silent_report_only=False, receipts=None, setup=None, studio=None,
           runner=None, edit_sizes=True, register=None, harmony=None, revoked=None, legato=None, e1=None,
           grandfathered=(), hookmap=None):
    contract_path = Path(contract_path).resolve()
    c = json.loads(contract_path.read_text(encoding="utf-8"))
    if c.get("schema") != "mg.accept.contract/1":
        raise Error("contract schema must be mg.accept.contract/1")
    for k in ("title", "weights", "dialect", "lead"):
        if not isinstance(c.get(k), str) or not c[k]:
            raise Error("contract needs " + k)
    exe = Path(bin_dir) / "midigenesis.exe"
    files = {k: pinned(contract_path.parent, c.get(k), k) for k in ("final", "parent", "original")}
    steps = [pinned(contract_path.parent, ref, "chain step %d" % k) for k, ref in enumerate(c.get("chain", []))]
    step_ids = [ref.get("id", "chain step %d" % k) for k, ref in enumerate(c.get("chain", []))]
    s = {k: suggest(exe, c, v) for k, v in files.items()}
    out = dict(schema="mg.accept.verdict/1", title=c["title"], reader_sha256=sha(exe),
               hashes={k: {p: sha(v[p]) for p in v} for k, v in files.items()},
               scores={k: dict(chart=v["chart"]["score"], midi=v["midi"]["score"]) for k, v in s.items()},
               hook="not judged (report-only, decision 136)", scope="report-only (decision 131)")
    causes, inconclusive = [], []
    for k, v in s.items():
        if not v.get("verified") or not v.get("hard_gate"):
            inconclusive.append("%s: not verified or failed the hard gate" % k)
    if len({v["track"] for v in s.values()}) != 1:
        inconclusive.append("lead track differs: %s" % sorted({v["track"] for v in s.values()}))
    track = s["final"]["track"]
    moves = {k: {} for k in files}
    full = {k: analyze_known(exe, c, files[k]["midi"], track, moves[k]) for k in files}
    notes = {k: lanes(files[k]["midi"]) for k in files}
    records = []
    for ref in ("parent", "original"):                       # 10A: two records, never a sum of step deltas
        d = {side: s["final"][side]["score"] - s[ref][side]["score"] for side in ("chart", "midi")}
        terms = {side: sorted(set(s["final"][side]["known"]) ^ set(s[ref][side]["known"])) for side in ("chart", "midi")}
        full_diff = sorted(full["final"] ^ full[ref])
        n_final, n_ref = notes["final"], notes[ref]
        counts = sorted(l for l in set(n_final[0]) | set(n_ref[0])
                        if len(n_final[0].get(l, [])) != len(n_ref[0].get(l, [])))
        moved = sum(sum(a[0] != b[0] for a, b in zip(sorted(n_ref[0][l]), sorted(n_final[0][l])))
                    for l in n_final[0] if l in n_ref[0] and l not in counts)
        repitched = sum(sum(a[2] != b[2] for a, b in zip(sorted(n_ref[0][l]), sorted(n_final[0][l])))
                        for l in n_final[0] if l in n_ref[0] and l not in counts)
        r = dict(reference=ref, delta=d, strict_gain=all(x > FLOOR for x in d.values()), terms_changed=terms,
                 full_terms_changed=full_diff, attack_count_changed=counts, chunks_equal=n_final[1] == n_ref[1],
                 onsets_moved=moved, pitches_changed=repitched)
        records.append(r)
        for side, diff in terms.items():
            if diff:
                inconclusive.append("%s known terms differ from %s: %s" % (side, ref, ", ".join(diff)))
        if full_diff and ref == "original":
            inconclusive.append("analyze --all known set differs from O (ruling 134): %s" % ", ".join(full_diff[:5]))
        # Decision 171: added or removed notes are allowed; attack_count_changed is reported, never a refusal.
        if not r["chunks_equal"]:
            inconclusive.append("MIDI chunk layout differs from " + ref)
        if not r["strict_gain"]:
            causes.append("gain against %s not above %g (chart %+.12f, midi %+.12f)" % (ref, FLOOR, d["chart"], d["midi"]))
    out["records"] = records
    # The real parent chain, O first: every step against its own parent (lead reproof method).
    walk = [("O", files["original"])] + list(zip(step_ids, steps))
    if out["hashes"]["parent"] != out["hashes"]["original"]:
        walk.append(("parent", files["parent"]))
    walk.append(("final", files["final"]))
    cache = {"O": s["original"], "parent": s["parent"], "final": s["final"]}
    walk_files = dict(walk)
    chain_rows, first_fail = [], None
    for (prev_id, _), (cur_id, cur) in zip(walk, walk[1:]):
        sc = cache.get(cur_id) or suggest(exe, c, cur)
        cache[cur_id] = sc
        prev = cache[prev_id]
        d = {side: sc[side]["score"] - prev[side]["score"] for side in ("chart", "midi")}
        known = full.get(cur_id) if cur_id in ("parent", "final") else analyze_known(exe, c, cur["midi"], track)
        real_id = c[cur_id].get("id", cur_id) if cur_id in ("parent", "final") else cur_id
        row = dict(step=cur_id, parent=prev_id, delta=d, hard_gate=bool(sc.get("hard_gate")),
                   terms_equal_O=known == full["original"], codes=[])
        if revoked and real_id in revoked:      # Music's ledger/revoked.tsv; store step.json files keep valid=true
            row["codes"].append("chain_revoked")
            row["revoked_id"] = real_id
        if not all(x > FLOOR for x in d.values()):
            row["codes"].append("chain_not_improving")
        if not row["hard_gate"]:
            row["codes"].append("chain_gate_false")
        if not row["terms_equal_O"]:
            row["codes"].append("chain_terms_differ")
            row["exempt_134"] = cur_id != "final"
            row["terms_differ"] = sorted(known ^ full["original"])[:5]
        blocking = [x for x in row["codes"] if not (x == "chain_terms_differ" and row.get("exempt_134"))]
        if blocking and first_fail is None:
            first_fail = dict(step=cur_id, codes=blocking)
        # RG7 drift of this step against O, beside its role_separation gain (the lever that moved lanes; report only
        # per step, the final pair's RG7 result below is the blocking one).
        drift = ev.register_check(cur["midi"].read_bytes(), files["original"]["midi"].read_bytes(), register)
        row["register_drift"] = {k: dict(shift=v["shift"], out=v["out"], share=round(v["share"], 4), codes=v["codes"])
                                 for k, v in drift["lanes"].items() if v["codes"]}
        row["role_separation_gain"] = {side: sc[side]["known"].get("arrangement.role_separation", 0) -
                                       prev[side]["known"].get("arrangement.role_separation", 0)
                                       for side in ("chart", "midi") if "arrangement.role_separation" in sc[side]["known"]}
        if edit_sizes:   # decision 144: reporting only, never read by a verdict
            row["edit_size"] = ev.edit_size(walk_files[prev_id]["midi"].read_bytes(), cur["midi"].read_bytes())
        chain_rows.append(row)
    out["chain"] = dict(steps=chain_rows, first_failure=first_fail,
                        revoked_list=revoked.get("sha256") if isinstance(revoked, dict) else None)
    if edit_sizes:
        total = sum(r["edit_size"]["notes_changed"] for r in chain_rows)
        points = 100 * sum(r["delta"]["chart"] for r in chain_rows)
        out["chain"]["edit_size_total"] = dict(
            notes_changed=total, **{k: sum(r["edit_size"][k] for r in chain_rows) for k in ("pitch", "onset", "length", "velocity")},
            lanes_touched=sorted({l for r in chain_rows for l in r["edit_size"]["lanes_touched"]}),
            chart_points=points, points_per_100_changes=100 * points / total if total else None,
            note="decision 144: reporting only; never affects a verdict")
    if first_fail:
        target = inconclusive if "chain_gate_false" in first_fail["codes"] else causes
        target.append("%s at %s" % (", ".join(first_fail["codes"]), first_fail["step"]))
    out["source"] = source_bytes(files["final"]["source"], files["parent"]["source"], c["parent"].get("spans"))
    if not out["source"]["line_endings_equal"]:
        inconclusive.append("line endings or BOM differ from the parent")
    if out["source"].get("outside_spans"):
        inconclusive.append("source changes outside the recorded spans: %s" % out["source"]["outside_spans"][:5])
    chart = s["final"]["chart"]["score"]
    if not chart > GOAL:
        causes.append("CHART %.15f is not above %.2f" % (chart, GOAL))
    if c.get("recorded"):
        out["recorded_match"] = {k: abs(c["recorded"][k] - s["final"][k]["score"]) <= 1e-12 for k in c["recorded"]}
    # RG7 register guard (owner ruling "Guard, accept <90"): blocking unless the rule says report_only.
    reg = ev.register_check(files["final"]["midi"].read_bytes(), files["original"]["midi"].read_bytes(), register)
    out["register"] = {k: reg[k] for k in ("rule", "lanes", "codes", "flagged", "missing_lanes", "blocking")}
    if reg["blocking"]:
        causes.append("%s (RG7): %s" % (", ".join(reg["codes"]), {k: "shift %+g, out %d/%d" % (
            reg["lanes"][k]["shift"], reg["lanes"][k]["out"], reg["lanes"][k]["total"]) for k in reg["flagged"]}))
    # Decision 154: HD1, pcset30 and bass_line (harmony drift) and legato and held_ratio block unless report only.
    hd = ev.harmony_drift(files["final"]["midi"].read_bytes(), files["original"]["midi"].read_bytes(), track, harmony)
    out["harmony_drift"] = {k: hd[k] for k in ("rule", "scale", "lanes", "flagged", "codes", "rules", "blocking",
                                                "bass_line", "bass_line_provenance", "missing_lanes")}
    show = lambda k: ("codes %s, new pc %d/%d, same interval %+d on %d%%" % (
        hd["lanes"][k]["codes"], hd["lanes"][k]["new_pc"], hd["lanes"][k]["notes"], hd["lanes"][k]["same_interval"],
        round(100 * hd["lanes"][k]["same_interval_share"])) if k in hd["lanes"] else "") + (
        " bass_line changed %d of %d lowest" % (hd["bass_line"][k]["changed"], hd["bass_line"][k]["lowest"])
        if hd["bass_line"].get(k, {}).get("changed") else "")
    for name, r in hd["rules"].items():
        if r["blocking"]:
            causes.append("%s (%s): %s" % (name, ", ".join(r["codes"]), {k: show(k) for k in r["lanes"]}))
    lg = ev.legato_check(files["final"]["midi"].read_bytes(), files["original"]["midi"].read_bytes(), legato)
    out["legato"] = {k: lg[k] for k in ("rule", "lanes", "flagged", "codes", "rules", "missing_lanes",
                                        "blocking")}
    for name, r in lg["rules"].items():
        if r["blocking"]:
            causes.append("%s (%s): %s" % (name, ", ".join(r["codes"]), {k: "held x%.2f%s" % (
                lg["lanes"][k]["ratio"] or 0, ", %d longer, max +%d ticks" % (
                    lg["lanes"][k]["longer_than_o"], lg["lanes"][k]["largest_stretch"])
                if lg["lanes"][k].get("longer_than_o") else "") for k in r["lanes"]}))
    out["playable_range"] = ev.playable_range(files["final"]["midi"].read_bytes())
    # E1 (decision 160): lead interval entropy against O; blocks only for a new step (registration) and not report-only.
    reg_e1 = registration(c["final"], files["final"]["midi"], grandfathered)
    term = ev.E1_RULE["term"]   # the scorer's CHART term, as Music's ent160.py reads it; never recomputed here
    e = ev.entropy_check(s["final"]["chart"]["known"].get(term), s["original"]["chart"]["known"].get(term), e1,
                         reg_e1["status"] == "new")
    out["e1"] = dict(e, lead=track, registration=reg_e1)
    # Decision 168: flag (report only, E1 still blocks) a lead with fewer than 24 moving intervals on either side.
    mv = {}
    for k, side in (("final", "final"), ("original", "o")):
        n = moves[k].get("scorer")
        mv[side] = n if n is not None else moving_intervals(files[k]["midi"], track)
        mv[side + "_source"] = "scorer (melody.stepwise_ratio moves)" if n is not None else "computed (top line, scorer track)"
    out["e1"]["moving_intervals"] = mv
    out["e1"]["flags"] = ["e1_short_lead"] if min(mv["final"], mv["o"]) < SHORT_LEAD else []
    out["lane_counts"] = lane_counts(files["final"]["midi"].read_bytes(), files["original"]["midi"].read_bytes(),
                                     notes["final"][0], notes["original"][0])
    if e["blocking"]:
        causes.append("e1_entropy_drop (E1): lead %s normalised interval entropy %.6f vs O %.6f, delta %+.6f (limit -%g; "
                      "bits %.6f vs %.6f)" % (track, e["final"]["norm"], e["o"]["norm"], e["delta"], e["rule"]["max_drop"],
                                              e["final"]["bits"], e["o"]["bits"]))
    # HD1 in the stamp only while every decision-154 sound rule blocks; any report-only switch drops it. +E1 when E1
    # is in blocking mode for this step.
    out["rules_stamp"] = stamp(hd["rule"], lg["rule"], e["blocking_mode"])
    # Hook survival (decisions 161 and 163): report only; never a cause and never part of the stamp.
    out["hook_survival"] = "not measured (no hook map supplied)" if hookmap is None else dict(
        ev.hook_survival(hookmap["map"], files["final"]["midi"].read_bytes(), out["hashes"]["original"]["midi"]),
        map=dict(name=hookmap["name"], sha256=hookmap["sha256"]))
    out["rule_hashes"] = rule_hashes(rule_modes(keymap, silent_report_only, revoked, register, harmony, legato,
                                                e["blocking_mode"], hookmap))
    low = []
    for lane, final_notes in notes["final"][0].items():
        floors = [min(n[3] for n in notes[r][0][lane]) for r in ("parent", "original") if notes[r][0].get(lane)]
        if floors and final_notes:
            low += [dict(track=lane, tick=n[0], key=n[2], velocity=n[3]) for n in final_notes if n[3] < min(floors)]
    out["sound"] = dict(decision="pending" if low else "not_required", notes_below_lane_minimum=len(low),
                        first=low[:5], why="needs MG-3608 receipts" if low else "no note below the parent or O lane minimum")
    receipt_pending = []
    if keymap is not None:
        studio = studio or os.environ.get("MG_STUDIO") or Path(bin_dir) / "midigenesis_studio_core.exe"
        chain = [step["midi"].read_bytes() for step in steps]
        u = ev.silent_with_receipts(keymap, files["final"]["midi"].read_bytes(), files["parent"]["midi"].read_bytes(),
                                    files["original"]["midi"].read_bytes(), silent_report_only, c["title"],
                                    receipts, studio, setup, runner, [files["original"]["midi"].read_bytes()] + chain)
        out["silent"] = {k: u[k] for k in ("blocking_total", "split", "silent_new", "unknown_new", "unresolved_new",
                                           "resolved_by_group_bound", "lanes", "unknown_lanes",
                                           "unresolved_lanes", "codes", "rule", "keymap_sha256", "keymap_sources",
                                           "pairing", "blocking", "receipts")}
        if u["refused"]:
            where = dict(silent_new=u["lanes"], needs_probe=u["unknown_lanes"], needs_review=u["unresolved_lanes"])
            receipt_pending = ["%s (decision 140): %s" % (code, where[code]) for code in u["codes"]]
    else:
        out["silent"] = "not measured (no keymap supplied)"
    # Decision 141: note lengths against O's shortest per lane; a gate receipt clears a cell, else the title is pending.
    lengths = ev.length_check(files["final"]["midi"].read_bytes(), files["original"]["midi"].read_bytes(),
                              silent_report_only, keymap=keymap)
    if lengths["cells"] and receipts is not None:
        studio = studio or os.environ.get("MG_STUDIO") or Path(bin_dir) / "midigenesis_studio_core.exe"
        proven, _ = ev.audibility_cells(lengths["cells"], c["title"], receipts, studio, setup, runner)
        lengths = ev.length_check(files["final"]["midi"].read_bytes(), files["original"]["midi"].read_bytes(),
                                  silent_report_only, proven, keymap)
    out["lengths"] = {k: lengths[k] for k in ("rule", "below", "exempt_one_tick", "lanes", "codes", "blocking")}
    pending = receipt_pending + (["needs_length_probe (decision 141): %s" % {k: "O min %d cand min %d below %d" % (
        v["o_min"], v["cand_min"], v["below"]) for k, v in lengths["lanes"].items() if v["below"]}]
        if lengths["refused"] else [])
    out["causes"] = inconclusive + causes + pending
    out["verdict"] = ("inconclusive" if inconclusive else "retained reference" if causes else
                      "pending" if pending else "strict pass")
    out["states"] = dict(strict=out["verdict"], installed="unchanged (never written here)")
    return out


def stamp(harmony_rule, legato_rule, e1_blocking):
    """The rules stamp: HD1 only while every decision-154 sound rule blocks; +E1 when E1 is in blocking mode."""
    full = all(harmony_rule.get(k) is False for k in ("report_only", "pcset30_report_only", "bass_line_report_only")) \
        and all(legato_rule.get(k) is False for k in ("stretch_report_only", "ratio_report_only"))
    return (RULES_STAMP if full else RULES_STAMP.replace("+HD1", "")) + ("+E1" if e1_blocking else "")


def run_rules(keymap=None):
    """The stamp and rule_hashes of a default acceptance (no report-only switch; a new step, so E1 blocks), as the
    experiment runner calls it. Every result.json carries these at its top level."""
    return dict(rules_stamp=stamp(ev.HARMONY_RULE, ev.LEGATO_RULE, not ev.E1_RULE["report_only"]),
                rule_hashes=rule_hashes(rule_modes(keymap, e1_blocking=not ev.E1_RULE["report_only"])))


def rule_table():
    """Rule id -> the functions that implement it (128-142 and chain_revoked live in accept() itself)."""
    return {"128-142": [accept, pinned, suggest, analyze_known, lanes, source_bytes], "chain_revoked": [accept],
            "RG7": [ev.register_check, ev.pitched_lanes], "HD1": [ev.harmony_drift], "pcset30": [ev.harmony_drift],
            "bass_line": [ev.harmony_drift], "legato": [ev.legato_check], "held_ratio": [ev.legato_check],
            "E1": [ev.entropy_check, registration, suggest, analyze_known, moving_intervals],
            "silent_140": [ev.silent_new, ev.silent_with_receipts], "lengths_141": [ev.length_check],
            "hook_161": [ev.lead_top_line, ev.hook_survival]}


def rule_hashes(modes):
    """The two tool files' sha256 and, per rule (ordered by id), the sha256 of its functions' source joined by one
    newline (UTF-8), with whether it was enabled and in blocking mode. Hashing goes through review-serve."""
    rules = []
    for rid, fns in sorted(rule_table().items()):
        text = "\n".join(inspect.getsource(f) for f in fns)
        rules.append(dict(id=rid, functions=["%s.%s" % (Path(inspect.getsourcefile(f)).stem, f.__name__) for f in fns],
                          enabled=modes[rid][0], blocking_mode=modes[rid][1], code_sha256=ev.bytes_hash(text.encode("utf-8"))))
    return dict(files={"accept.py": sha(HERE / "accept.py"), "review_evidence.py": sha(HERE / "review_evidence.py")},
                rules=rules)


def main():
    p = argparse.ArgumentParser(description="MG-3628 independent acceptance of one chart pair")
    p.add_argument("contract", type=Path)
    p.add_argument("--bin-dir", type=Path, required=True)
    p.add_argument("--keymap", type=Path, help="mg.kit.keymap/1 JSON (decision 140 silent-key rule)")
    p.add_argument("--silent-report-only", action="store_true", help="diagnostics only: report silent keys")
    p.add_argument("--receipts", type=Path, help="MG-3608 receipt folder; a proven key cell clears it")
    p.add_argument("--setup", type=Path, help="MG-3608 setup JSON for the key check")
    p.add_argument("--studio", type=Path, help="midigenesis_studio_core.exe (default: MG_STUDIO, then --bin-dir)")
    p.add_argument("--register-report-only", action="store_true", help="RG7 as a report only (default: blocking)")
    # Decision 154: the sound rules block by default; each has a report-only switch (like RG7's).
    p.add_argument("--harmony-report-only", action="store_true", help="HD1 (one raw interval on >50%% of a lane's "
                   "notes) as a report only")
    p.add_argument("--pcset30-report-only", action="store_true", help="pcset30 (a non-lead lane with >=30%% new "
                   "pitch classes) as a report only")
    p.add_argument("--bass-line-report-only", action="store_true", help="bass_line (bass and lowest part keep O's "
                   "pitch classes apart from +-1/+-2 in-key snaps) as a report only")
    p.add_argument("--legato-report-only", action="store_true", help="legato (a note longer than O's on lanes 10, 11, "
                   "13, 17-20) as a report only")
    p.add_argument("--held-ratio-report-only", action="store_true", help="held_ratio (a lane held over 1.25x O) as "
                   "a report only")
    p.add_argument("--harmony-blocking", action="store_true", help="no-op (kept for old commands; HD1 blocks)")
    p.add_argument("--harmony-rule", choices=["pcset30"], help="no-op (kept for old commands; pcset30 blocks)")
    p.add_argument("--revoked", type=Path, help="revoked.tsv (first column: step id); a listed step is chain_revoked")
    p.add_argument("--no-edit-size", action="store_true", help="leave out the decision 144 edit-size report")
    p.add_argument("--grandfathered", type=Path, help="step ids (one per line, # comments) reported only under E1")
    p.add_argument("--hookmap", type=Path, help="Music's frozen hook map (hookmaps/maps/<id>.json): report hook "
                   "survival 0..1 and the 'lead/hook replaced' label (report only)")
    p.add_argument("--e1-report-only", action="store_true", help="E1 (lead interval entropy drop over 0.2 bits) as a "
                   "report only")
    a = p.parse_args()
    register = dict(report_only=True) if a.register_report_only else None
    harmony = dict(report_only=a.harmony_report_only, pcset30_report_only=a.pcset30_report_only,
                   bass_line_report_only=a.bass_line_report_only)
    legato = dict(stretch_report_only=a.legato_report_only, ratio_report_only=a.held_ratio_report_only)
    km = rv = hm = None
    try:
        km = json.loads(a.keymap.read_text(encoding="utf-8")) if a.keymap else None
        if a.hookmap:
            hm = dict(map=json.loads(a.hookmap.read_text(encoding="utf-8")), name=a.hookmap.name, sha256=sha(a.hookmap))
            if not isinstance(hm["map"], dict):
                raise Error("hook map is not a JSON object")
        listed = ()
        if a.grandfathered:
            listed = tuple(x.strip() for x in a.grandfathered.read_text(encoding="utf-8").splitlines()
                           if x.strip() and not x.strip().startswith("#"))
        if a.revoked:
            rows = a.revoked.read_text(encoding="utf-8").splitlines()
            rv = {line.split("\t")[0].strip(): True for line in rows[1:] if line.strip()}
            rv["sha256"] = sha(a.revoked)
        result = accept(a.contract, a.bin_dir, km, a.silent_report_only, a.receipts, a.setup, a.studio,
                        edit_sizes=not a.no_edit_size, register=register, harmony=harmony, revoked=rv, legato=legato,
                        e1=dict(report_only=a.e1_report_only), grandfathered=listed, hookmap=hm)
    except (Error, ValueError, OSError, KeyError, json.JSONDecodeError) as e:
        result = dict(schema="mg.accept.verdict/1", verdict="error", causes=[str(e)], rules_stamp=RULES_STAMP,
                      rule_hashes=rule_hashes(rule_modes(km, a.silent_report_only, rv, register, harmony, legato,
                                                         hookmap=hm or a.hookmap)))
    print(ev.canonical(result, "indent1"))
    return 0 if result["verdict"] == "strict pass" else 3


if __name__ == "__main__":
    sys.exit(main())
