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
not comparable: lost or gained terms, a different lead, a failed hard gate, changed attacks or chunks, bytes outside
the recorded spans), "retained reference" (comparable but a threshold or a gain fails, or the RG7 register guard:
a non-drum lane, codes 01-07 exempt, with a note outside O's lane [min-7, max+7] or a median shift above 7
semitones; codes register_out_of_range, register_median_shift; and decision 154's sound rules against O, each
blocking unless its --<rule>-report-only switch is given: HD1 harmony_same_interval, pcset30 harmony_pcset,
bass_line bass_snap/bass_line_changed, legato legato_stretch on lanes 10, 11, 13 and 17-20, held_ratio legato_ratio
over 1.25x O's held duration) and "strict pass". Sound is a separate decision: "not_required", or "pending" when a note falls below the parent's or
O's lane minimum (needs an MG-3608 receipt; owner decisions 108 and 110). Hooks are not judged (decision 136).
Exit code 0 for strict pass, 3 for any other verdict, 2 for a usage error.

MG-3641 batch mode: python -I accept.py --batch BATCH.json --bin-dir DIR [--guard-first] [the switches above]
BATCH (mg.suggest.score_batch.input/1) names dialect, weights, lead, optional title, the pinned original and the pinned
candidates. Every candidate gets the guard sections above against O (parent = O, no chain), one verdict per guard
(pass, fail, report_only, pending, not_measured) and refused_by (the first "fail" in GUARD_ORDER); the candidates to
score go to one `midigenesis suggest --score-batch` start, which gives scores, v1 terms, chart_v2 and the E1 delta.
With --guard-first a refused candidate is not scored. Prints mg.accept.batch/1; exit 0 when the batch ran, 3 when it
stopped (verdict error), 2 for a usage error. Chain, span and gain checks stay in single acceptance.
"""
import argparse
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


def run(exe, args, timeout=300):
    p = subprocess.run([str(exe)] + [str(a) for a in args], capture_output=True, timeout=timeout, stdin=subprocess.DEVNULL)
    if p.returncode != 0:
        raise Error("reader failed: " + (p.stdout + p.stderr).decode(errors="replace")[:300])
    return p.stdout.decode()


def suggest(exe, c, pair):
    return json.loads(run(exe, ["suggest", pair["source"], "--reference-midi", pair["midi"],
                                "--source-sha256", sha(pair["source"]), "--midi-sha256", sha(pair["midi"]),
                                "--dialect", c["dialect"], "--weights", c["weights"], "--lead", c["lead"], "--json"]))


def analyze_known(exe, c, midi, track):
    """The full analyze --all known set (ruling 134): every metric with unknown == false."""
    out = run(exe, ["analyze", midi, "--weights", c["weights"], "--all", "--melody-track", track])
    doc = json.loads(out[out.index("{"):])
    known = set()

    def walk(x, key=""):
        if isinstance(x, dict):
            if "unknown" in x and "value" in x:
                if not x["unknown"]:
                    known.add(key)
                return
            for k, v in x.items():
                walk(v, k)
        elif isinstance(x, list):
            for v in x:
                walk(v, key)
    walk(doc)
    return known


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
    if spans is not None and len(la) == len(lb):
        inside = lambda n: any(lo <= n <= hi for lo, hi in spans)
        out["outside_spans"] = [n for n in changed if not inside(n) and not lb[n - 1].lstrip().startswith(b"#")]
    elif spans is not None:
        out["outside_spans"] = ["line count changed"]
    return out


def guard_sections(final_raw, parent_raw, o_raw, chain_raws, track, title, bin_dir, keymap=None, silent_report_only=False,
                   receipts=None, setup=None, studio=None, runner=None, register=None, harmony=None, legato=None):
    """The decision-154 guard sections of one final pair against O, shared by single acceptance and the MG-3641 batch
    (one implementation, so both write the same bytes). Returns (sections as the verdict writes them, raw results).
    chain_raws: the MIDI bytes of the steps between O and the parent, in real parent-chain order."""
    reg = ev.register_check(final_raw, o_raw, register)
    hd = ev.harmony_drift(final_raw, o_raw, track, harmony)
    lg = ev.legato_check(final_raw, o_raw, legato)
    out = dict(register={k: reg[k] for k in ("rule", "lanes", "codes", "flagged", "missing_lanes", "blocking")},
               harmony_drift={k: hd[k] for k in ("rule", "scale", "lanes", "flagged", "codes", "rules", "blocking",
                                                 "bass_line", "bass_line_provenance", "missing_lanes")},
               legato={k: lg[k] for k in ("rule", "lanes", "flagged", "codes", "rules", "missing_lanes", "blocking")})
    u = None
    if keymap is not None:
        studio = studio or os.environ.get("MG_STUDIO") or Path(bin_dir) / "midigenesis_studio_core.exe"
        u = ev.silent_with_receipts(keymap, final_raw, parent_raw, o_raw, silent_report_only, title, receipts, studio,
                                    setup, runner, [o_raw] + list(chain_raws))
        out["silent"] = {k: u[k] for k in ("blocking_total", "split", "silent_new", "unknown_new", "unresolved_new",
                                           "resolved_by_group_bound", "lanes", "unknown_lanes",
                                           "unresolved_lanes", "codes", "rule", "keymap_sha256", "keymap_sources",
                                           "pairing", "blocking", "receipts")}
    else:
        out["silent"] = "not measured (no keymap supplied)"
    # Decision 141: note lengths against O's shortest per lane; a gate receipt clears a cell, else the title is pending.
    lengths = ev.length_check(final_raw, o_raw, silent_report_only, keymap=keymap)
    if lengths["cells"] and receipts is not None:
        studio = studio or os.environ.get("MG_STUDIO") or Path(bin_dir) / "midigenesis_studio_core.exe"
        proven, _ = ev.audibility_cells(lengths["cells"], title, receipts, studio, setup, runner)
        lengths = ev.length_check(final_raw, o_raw, silent_report_only, proven, keymap)
    out["lengths"] = {k: lengths[k] for k in ("rule", "below", "exempt_one_tick", "lanes", "codes", "blocking")}
    return out, dict(register=reg, harmony_drift=hd, legato=lg, silent=u, lengths=lengths)


def accept(contract_path, bin_dir, keymap=None, silent_report_only=False, receipts=None, setup=None, studio=None,
           runner=None, edit_sizes=True, register=None, harmony=None, revoked=None, legato=None):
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
    full = {k: analyze_known(exe, c, files[k]["midi"], track) for k in files}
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
        if counts:
            inconclusive.append("attack count changed against %s on %s" % (ref, ", ".join(counts)))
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
    raw = {k: files[k]["midi"].read_bytes() for k in files}
    sections, g = guard_sections(raw["final"], raw["parent"], raw["original"], [step["midi"].read_bytes() for step in steps],
                                 track, c["title"], bin_dir, keymap, silent_report_only, receipts, setup, studio, runner,
                                 register, harmony, legato)
    reg, hd, lg, u, lengths = g["register"], g["harmony_drift"], g["legato"], g["silent"], g["lengths"]
    out["register"] = sections["register"]
    if reg["blocking"]:
        causes.append("%s (RG7): %s" % (", ".join(reg["codes"]), {k: "shift %+g, out %d/%d" % (
            reg["lanes"][k]["shift"], reg["lanes"][k]["out"], reg["lanes"][k]["total"]) for k in reg["flagged"]}))
    # Decision 154: HD1, pcset30 and bass_line (harmony drift) and legato and held_ratio block unless report only.
    out["harmony_drift"] = sections["harmony_drift"]
    show = lambda k: ("codes %s, new pc %d/%d, same interval %+d on %d%%" % (
        hd["lanes"][k]["codes"], hd["lanes"][k]["new_pc"], hd["lanes"][k]["notes"], hd["lanes"][k]["same_interval"],
        round(100 * hd["lanes"][k]["same_interval_share"])) if k in hd["lanes"] else "") + (
        " bass_line changed %d of %d lowest" % (hd["bass_line"][k]["changed"], hd["bass_line"][k]["lowest"])
        if hd["bass_line"].get(k, {}).get("changed") else "")
    for name, r in hd["rules"].items():
        if r["blocking"]:
            causes.append("%s (%s): %s" % (name, ", ".join(r["codes"]), {k: show(k) for k in r["lanes"]}))
    out["legato"] = sections["legato"]
    for name, r in lg["rules"].items():
        if r["blocking"]:
            causes.append("%s (%s): %s" % (name, ", ".join(r["codes"]), {k: "held x%.2f%s" % (
                lg["lanes"][k]["ratio"] or 0, ", %d longer, max +%d ticks" % (
                    lg["lanes"][k]["longer_than_o"], lg["lanes"][k]["largest_stretch"])
                if lg["lanes"][k].get("longer_than_o") else "") for k in r["lanes"]}))
    out["playable_range"] = ev.playable_range(files["final"]["midi"].read_bytes())
    # HD1 in the stamp only while every decision-154 sound rule blocks; any report-only switch drops it.
    out["rules_stamp"] = RULES_STAMP if all(r["rule"].get(k) is False for r, ks in (
        (hd, ("report_only", "pcset30_report_only", "bass_line_report_only")),
        (lg, ("stretch_report_only", "ratio_report_only"))) for k in ks) else RULES_STAMP.replace("+HD1", "")
    low = []
    for lane, final_notes in notes["final"][0].items():
        floors = [min(n[3] for n in notes[r][0][lane]) for r in ("parent", "original") if notes[r][0].get(lane)]
        if floors and final_notes:
            low += [dict(track=lane, tick=n[0], key=n[2], velocity=n[3]) for n in final_notes if n[3] < min(floors)]
    out["sound"] = dict(decision="pending" if low else "not_required", notes_below_lane_minimum=len(low),
                        first=low[:5], why="needs MG-3608 receipts" if low else "no note below the parent or O lane minimum")
    receipt_pending = []
    out["silent"] = sections["silent"]
    if u is not None and u["refused"]:
        where = dict(silent_new=u["lanes"], needs_probe=u["unknown_lanes"], needs_review=u["unresolved_lanes"])
        receipt_pending = ["%s (decision 140): %s" % (code, where[code]) for code in u["codes"]]
    out["lengths"] = sections["lengths"]
    pending = receipt_pending + (["needs_length_probe (decision 141): %s" % {k: "O min %d cand min %d below %d" % (
        v["o_min"], v["cand_min"], v["below"]) for k, v in lengths["lanes"].items() if v["below"]}]
        if lengths["refused"] else [])
    out["causes"] = inconclusive + causes + pending
    out["verdict"] = ("inconclusive" if inconclusive else "retained reference" if causes else
                      "pending" if pending else "strict pass")
    out["states"] = dict(strict=out["verdict"], installed="unchanged (never written here)")
    return out


GUARD_ORDER = ("RG7", "HD1", "pcset30", "bass_line", "legato", "held_ratio", "length", "silent")


def guard_verdicts(g):
    """MG-3641: one {verdict, codes} per decision-154 guard (research R3). Only "fail" refuses; "pending" needs a receipt."""
    def rule(r):
        return dict(verdict="fail" if r["blocking"] else "report_only" if r["codes"] else "pass", codes=r["codes"])
    out = dict(RG7=rule(g["register"]))
    out.update({k: rule(g["harmony_drift"]["rules"][k]) for k in ("HD1", "pcset30", "bass_line")})
    out.update({k: rule(g["legato"]["rules"][k]) for k in ("legato", "held_ratio")})
    n = g["lengths"]
    out["length"] = dict(verdict="pending" if n["refused"] else "report_only" if n["codes"] else "pass", codes=n["codes"])
    u = g["silent"]
    out["silent"] = dict(verdict="not_measured", codes=[]) if u is None else dict(
        verdict="pending" if u["refused"] else "report_only" if u["codes"] else "pass", codes=u["codes"])
    return out


def lead_track(midi_raw, lead):
    """The O track whose name's first word is the lead lane code (the scorer's pinned lead track)."""
    names = [t["name"] for t in sa.read_smf(midi_raw)[1] if t["name"].split(" ")[0] == lead]
    if len(names) != 1:
        raise Error("O needs exactly one track for lead %s, found %d" % (lead, len(names)))
    return names[0]


def batch(batch_path, bin_dir, guard_first=False, keymap=None, silent_report_only=False, receipts=None, setup=None,
          studio=None, register=None, harmony=None, legato=None):
    """MG-3641: N candidates against one O; the guards in-process, the scorer started once (contract in
    specs/3641-mg-3641-chart-batch-scorer/contracts/score-batch.md)."""
    import tempfile
    import time
    start = time.perf_counter()
    batch_path = ev.safe(Path(batch_path).resolve())
    b = json.loads(batch_path.read_text(encoding="utf-8"))
    if b.get("schema") != "mg.suggest.score_batch.input/1":
        raise Error("batch schema must be mg.suggest.score_batch.input/1")
    for k in ("dialect", "weights", "lead"):
        if not isinstance(b.get(k), str) or not b[k]:
            raise Error("batch needs " + k)
    cands = b.get("candidates")
    if not isinstance(cands, list) or not 1 <= len(cands) <= 4096:
        raise Error("batch needs 1 to 4096 candidates")
    ids = [x.get("id") if isinstance(x, dict) else None for x in cands]
    if not all(isinstance(i, str) and i for i in ids) or len(set(ids)) != len(ids):
        raise Error("every candidate needs a unique non-empty id")
    folder = batch_path.parent
    o = pinned(folder, b.get("original"), "original")
    for part in o.values():
        ev.safe(part)
    o_raw = o["midi"].read_bytes()
    track = lead_track(o_raw, b["lead"])
    title = b.get("title") if isinstance(b.get("title"), str) else ""   # receipts are looked up by title
    starts = dict(probe=0)

    def runner(*a, **k):   # counts the studio probe-reader starts that --receipts causes
        starts["probe"] += 1
        return subprocess.run(*a, **k)
    records = []
    for cand_id, ref in zip(ids, cands):
        rec = dict(id=cand_id, status="error", reason=None, hashes=None, guards=None, refused_by=None, scores=None,
                   v1_terms=None, chart_v2=None, e1=None)
        try:
            files = pinned(folder, ref, "candidate " + cand_id)
            for part in files.values():
                ev.safe(part)
            rec["hashes"] = {p: sha(v) for p, v in files.items()}
            sections, g = guard_sections(files["midi"].read_bytes(), o_raw, o_raw, [], track, title, bin_dir, keymap,
                                         silent_report_only, receipts, setup, studio, runner, register, harmony, legato)
            rec.update(sections)
            rec["guards"] = guard_verdicts(g)
            rec["refused_by"] = next((k for k in GUARD_ORDER if rec["guards"][k]["verdict"] == "fail"), None)
            rec["status"] = "refused" if guard_first and rec["refused_by"] else "to_score"
            rec["_files"] = files
        except (Error, ValueError, OSError, KeyError) as e:
            rec["reason"] = str(e)
        records.append(rec)
    todo = [r for r in records if r["status"] == "to_score"]
    exe = Path(bin_dir) / "midigenesis.exe"
    out = dict(schema="mg.accept.batch/1", mode="guard-first" if guard_first else "score-all", reader_sha256=sha(exe),
               lead=b["lead"], lead_track=track, dialect=b["dialect"], weights=b["weights"],
               original=dict(hashes={p: sha(v) for p, v in o.items()}, scores=None), scorer_starts=0)
    if todo:
        with tempfile.TemporaryDirectory() as tmp:
            pair = lambda f: {p: dict(path=str(f[p]), sha256=sha(f[p])) for p in ("source", "midi")}
            doc = dict(schema="mg.suggest.score_batch.input/1", dialect=b["dialect"], weights=b["weights"], lead=b["lead"],
                       original=pair(o), candidates=[dict(id=r["id"], **pair(r["_files"])) for r in todo])
            (Path(tmp) / "in.json").write_text(json.dumps(doc), encoding="utf-8")
            out["scorer_starts"] = 1
            run(exe, ["suggest", "--score-batch", Path(tmp) / "in.json", "--out", Path(tmp) / "out.json", "--json"],
                timeout=300 + 30 * len(todo))
            report = json.loads((Path(tmp) / "out.json").read_text(encoding="utf-8"))
        so = report["original"]["suggest"]
        if so["track"] != track:
            raise Error("scorer lead track %s differs from %s" % (so["track"], track))
        out["original"]["scores"] = dict(chart=so["chart"]["score"], midi=so["midi"]["score"])
        rows = {r["id"]: r for r in report["candidates"]}
        for rec in todo:
            row = rows[rec["id"]]
            if row["status"] != "scored":
                rec.update(status="error", reason=row["reason"])
                continue
            sg = row["suggest"]
            rec.update(status="scored", scores=dict(chart=sg["chart"]["score"], midi=sg["midi"]["score"]),
                       v1_terms=dict(chart=sg["chart"]["known"], midi=sg["midi"]["known"]),
                       chart_v2=row["analysis"].get("chart_v2"), e1=row["e1"])
    for rec in records:
        rec.pop("_files", None)
    flags = [(harmony or {}).get(k) for k in ("report_only", "pcset30_report_only", "bass_line_report_only")] + [
        (legato or {}).get(k) for k in ("stretch_report_only", "ratio_report_only")]
    out.update(rules_stamp=RULES_STAMP if not any(flags) else RULES_STAMP.replace("+HD1", ""),
               probe_starts=starts["probe"], candidates=records,
               counts={k: sum(r["status"] == k for r in records) for k in ("scored", "refused", "error")},
               elapsed_seconds=round(time.perf_counter() - start, 3))
    return out


def main():
    p = argparse.ArgumentParser(description="MG-3628 independent acceptance of one chart pair")
    p.add_argument("contract", type=Path, nargs="?", help="mg.accept.contract/1 (omit with --batch)")
    p.add_argument("--batch", type=Path, help="MG-3641: mg.suggest.score_batch.input/1; N candidates against one O, "
                   "the scorer started once")
    p.add_argument("--guard-first", action="store_true", help="with --batch: guards first, refused candidates unscored")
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
    a = p.parse_args()
    if (a.contract is None) == (a.batch is None) or (a.guard_first and a.batch is None):
        p.error("give a contract, or --batch (with optional --guard-first)")
    harmony = dict(report_only=a.harmony_report_only, pcset30_report_only=a.pcset30_report_only,
                   bass_line_report_only=a.bass_line_report_only)
    legato = dict(stretch_report_only=a.legato_report_only, ratio_report_only=a.held_ratio_report_only)
    register = dict(report_only=True) if a.register_report_only else None
    if a.batch is not None:
        try:
            km = json.loads(a.keymap.read_text(encoding="utf-8")) if a.keymap else None
            result = batch(a.batch, a.bin_dir, a.guard_first, km, a.silent_report_only, a.receipts, a.setup, a.studio,
                           register, harmony, legato)
        except (Error, ValueError, OSError, KeyError, json.JSONDecodeError) as e:
            result = dict(schema="mg.accept.batch/1", verdict="error", causes=[str(e)], rules_stamp=RULES_STAMP)
        print(ev.canonical(result, "indent1"))
        return 3 if result.get("verdict") == "error" else 0
    try:
        km = json.loads(a.keymap.read_text(encoding="utf-8")) if a.keymap else None
        rv = None
        if a.revoked:
            rows = a.revoked.read_text(encoding="utf-8").splitlines()
            rv = {line.split("\t")[0].strip(): True for line in rows[1:] if line.strip()}
            rv["sha256"] = sha(a.revoked)
        result = accept(a.contract, a.bin_dir, km, a.silent_report_only, a.receipts, a.setup, a.studio,
                        edit_sizes=not a.no_edit_size,
                        register=dict(report_only=True) if a.register_report_only else None,
                        harmony=dict(report_only=a.harmony_report_only, pcset30_report_only=a.pcset30_report_only,
                                     bass_line_report_only=a.bass_line_report_only),
                        revoked=rv, legato=dict(stretch_report_only=a.legato_report_only,
                                                ratio_report_only=a.held_ratio_report_only))
    except (Error, ValueError, OSError, KeyError, json.JSONDecodeError) as e:
        result = dict(schema="mg.accept.verdict/1", verdict="error", causes=[str(e)], rules_stamp=RULES_STAMP)
    print(ev.canonical(result, "indent1"))
    return 0 if result["verdict"] == "strict pass" else 3


if __name__ == "__main__":
    sys.exit(main())
