"""MG-3628 (F19): independent acceptance of one proposed chart pair, in its own process, from files on disk.

  python -I accept.py CONTRACT.json [--bin-dir DIR] [--keymap KIT.json | --keymap-profile industrial | --genre G]
                    [--receipts DIR] [--setup SETUP.json]
                    [--studio EXE] [--silent-report-only]

--bin-dir is the folder holding midigenesis.exe; without it MG_BIN_DIR is used.

A minimal contract (paths relative to the contract file, sha256 of each file in lowercase hex):

  {"schema": "mg.accept.contract/1", "title": "103", "weights": "funk", "dialect": "funk", "lead": "STRINGS",
   "final":    {"source": {"path": "final.mgchart",  "sha256": "..."}, "midi": {"path": "final.mid",  "sha256": "..."}},
   "parent":   {"source": {"path": "parent.mgchart", "sha256": "..."}, "midi": {"path": "parent.mid", "sha256": "..."}},
   "original": {"source": {"path": "O.mgchart",      "sha256": "..."}, "midi": {"path": "O.mid",      "sha256": "..."}},
   "recorded": {"chart": 0.801518, "midi": 0.761316}}

title, weights, dialect and lead are required non-empty strings (lead is the lane code, as in the experiment
reference). final, parent and original are required; parent and original may be the same pair.
MG-3684: an industrial contract may give lead "map": the lane comes from the pinned lead-lane map
(resources/factory/industrial/lead-lanes.tsv, checked against its MANIFEST sha256, the file the product embeds) and the
verdict carries lead_map; an unknown or absent title, a stale map, the funk dialect or a title that is not three digits
is an error verdict (the lead stays unscored, never guessed). MG-3685: --keymap-profile industrial uses the pinned
industrial kit key map (kit full5, the album-1 render kit: resources/kit/keymaps/industrial-full5.json, MANIFEST-checked) as
--keymap would. MG-3688: --genre funk|industrial takes the kit key map from the pinned genre table
(resources/factory/genre-selection.json, MANIFEST-checked, the file the product embeds); the contract's weights and
dialect must be the genre's, the verdict carries selection {genre, table_version, dialect, weights, weights_version,
judge_profile, keymap, keymap_sha256}, and a genre without a pinned key map (funk) is an error verdict.

CONTRACT (mg.accept.contract/1) names the title, profile, dialect, lead lane, and three pinned pairs: final, parent
(the immediate step) and original (the trusted O), each {"source": {path, sha256}, "midi": {path, sha256}}. Optional:
parent "spans" (1-based [first, last] source lines the step was allowed to change) and "recorded" {chart, midi}
(the proposing run's scores, compared, never used), and "chain": the pinned pairs (each {"id", "source", "midi"})
of the steps between O and the parent in real parent-chain order (from the step records, never by step number);
final and parent may carry their step "id". MG-3686: parent may name "provenance" (a mg.provenance.forward/1 record,
checked by `factory provenance check`; provenance_mismatch refuses) and "cohort" ("factory": a missing record refuses,
provenance_missing; --require-provenance makes that so for every parent that is not O). The verdict's provenance
section reads historical, forward, legacy_step_record or missing. With --revoked TSV (Music's ledger/revoked.tsv, first column the step id)
a listed step on the chain is refused (chain_revoked).
Every step from O to the final pair must beat its own parent by more than 1e-9 on CHART and MIDI
(chain_not_improving), pass the hard gate (chain_gate_false) and keep O's full analyze --all term set
(chain_terms_differ; on an intermediate step this is reported with exempt_134, never blocking, ruling 134: only the
final set must equal O's). The silent-key check carries note identities along the same chain. Paths are
relative to the contract file.
MG-3678: the silent-key (decision 140) and length (decision 141) sections also run in the product, `studio sound check`
in midigenesis_studio_core (--studio, MG_STUDIO, then --bin-dir), on the same files and proven receipt cells; these
review scripts stay the parity oracle. The sections carry source and parity, a sound_check section names the key map
hash and the product status (pending without a key map, never pass), and a disagreement or a missing program makes the
verdict "inconclusive" (sound parity mismatch).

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
O's lane minimum (needs an MG-3608 receipt; owner decisions 108 and 110), or "proven" when every such cell has an exact
passing receipt (MG-3628 T014, rule version MG-3628: same title, track, key, velocity, keymap shift, mix, kit and probe
build, --receipt-build or the studio program's sha256; a cell with cc7/cc11 at the attack is "unclearable: controller
state"). The sound decision never changes the verdict (FR-6). Hooks are not judged (decision 136).
E1 (owner decision 160, MG-3640): the scorer's CHART term melody.interval_entropy (the normalised lead interval
entropy: top note per onset, rests skipped, unsigned semitones in 13 bins 0..11 and 12+, bits / log2 13), read from the
suggest output, is reported against O on every verdict with its bits beside it. It blocks (retained reference, e1_entropy_drop) when the
normalised value falls more than 0.2 below O's, only for a NEW step: one not in the built-in list of the eight strict steps of decision 154 or in
--grandfathered FILE (one step id per line, # comments). Decision 184 grandfathers only those eight credited crossings:
Music's step.json beside the final MIDI (matched by MIDI hash and step id) supplies the step id and its registration time,
which is reported (registered_before_since) but never grandfathers a step. Every other step counts as new.
--e1-report-only keeps it a report. The stamp gains +E1 when E1 is in blocking mode.
Every verdict carries rule_hashes beside the stamp: the sha256 of accept.py and review_evidence.py and, per rule, its
functions, whether it ran and blocked, and the sha256 of its functions' source, so a replay shows which rules ran.
With --hookmap (Music's frozen hookmaps/maps/<id>.json, decision 161) the verdict reports hook survival 0..1 of O's
hook occurrences in the final lead, labelled "lead/hook replaced" at 0 (decision 163); report only, never a cause.
The verdict's `states` keeps the title's five states apart (FR-7): private, reversed and installed are never written
here, strict is the verdict, and audio_qualified is the sound decision (pending, not_required, or not judged on an error).
Exit code 0 for strict pass, 3 for any other verdict, 2 for a usage error.

MG-3641 batch mode: python -I accept.py --batch BATCH.json --bin-dir DIR [--guard-first] [the switches above]
BATCH (mg.suggest.score_batch.input/1) names dialect, weights, lead, optional title, the pinned original and the pinned
candidates. Every candidate gets the guard sections above against O (parent = O, no chain), one verdict per guard
(pass, fail, report_only, pending, not_measured) and refused_by (the first "fail" in GUARD_ORDER); the candidates to
score go to one `midigenesis suggest --score-batch` start, which gives scores, v1 terms, chart_v2 and the E1 delta.
With --guard-first a refused candidate is not scored. Prints mg.accept.batch/1; exit 0 when the batch ran, 3 when it
stopped (verdict error), 2 for a usage error. Each scored candidate also carries `strict` (decision 146): the verdict
and causes this script gives the contract {final: the candidate, parent: O, original: O, no chain} with the same
switches, from the same verdict() code. Every pinned row carries `category` (decision 181).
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
# E1 (decisions 160, 184): only the eight strict steps below (or --grandfathered) are grandfathered; E1_SINCE is reported only.
E1_SINCE = "2026-12-17T17:00:00Z"
UTC_FORMAT = "%Y-%m-%dT%H:%M:%SZ"
SHORT_LEAD = 24   # decision 168: fewer moving (non-zero) lead intervals than this on either side flags e1_short_lead
GRANDFATHERED = ("057-s005", "075-s003", "076-s008", "103-s006", "133-s018", "137-s025", "148-s006", "169-s004")
# MG-3702 (owner decision 242, "yes, give the loudness spread no credit"): the official CHART holds this term at O.
VR_TERM, VR_CAP05 = "expression.velocity_range", 0.005


class Error(Exception):
    pass


# MG-3684/MG-3685: the pinned industrial resources, read from the same files the product embeds; each is checked
# against its resources/MANIFEST.json sha256 (over the bytes with CRLF folded to LF, as the manifest records it).
MANIFEST = HERE.parents[2] / "resources" / "MANIFEST.json"
KEYMAP_PROFILES = {"industrial": "kit.keymap.industrial-full5"}   # MG-3685 amendment 001: the album-1 render kit
LEAD_MAP_ID = "factory.leadmap.industrial"
LEAD_UNKNOWN = "lead unknown (no SOUND LEAD)"   # MG-3684 amendment 001: the exact per-title wording


def manifest_text(row_id, manifest=None):
    """The text (LF line ends) of a manifest resource after its sha256 check; Error on a missing row or a stale file."""
    manifest = Path(manifest or MANIFEST)
    rows = [r for r in json.loads(manifest.read_text(encoding="utf-8"))["resources"] if r["id"] == row_id]
    if len(rows) != 1:
        raise Error("resource %s is not in %s" % (row_id, manifest))
    raw = (manifest.parents[1] / rows[0]["path"]).read_bytes().replace(b"\r\n", b"\n")
    if ev.bytes_hash(raw) != rows[0]["sha256"]:
        raise Error("stale %s: %s differs from its MANIFEST sha256" % (row_id, rows[0]["path"]))
    return raw.decode("utf-8")


GENRE_TABLE_ID = "factory.genre.selection"   # MG-3688: resources/factory/genre-selection.json


def select_genre(name, manifest=None):
    """MG-3688: (selection record, key map) of a genre from the pinned genre table, as the product's genreSelection.
    Error "unknown genre ..." or "genre G has no pinned kit keymap" (never another genre's map)."""
    table = json.loads(manifest_text(GENRE_TABLE_ID, manifest))
    genres = table["genres"]
    if name not in genres:
        raise Error("unknown genre '%s' (known: %s)" % (name, ", ".join(sorted(genres))))
    row = genres[name]
    if row["keymap"] is None:
        raise Error("genre %s has no pinned kit keymap" % name)
    km = json.loads(manifest_text(row["keymap"], manifest))
    return dict(genre=name, table_version=table["version"], dialect=row["dialect"], weights=row["weights"],
                weights_version=row["weights_version"], judge_profile=row["judge_profile"], keymap=row["keymap"],
                keymap_sha256=ev.fingerprint(km)), km


def profile_keymap(name, manifest=None):
    """MG-3685: the pinned mg.kit.keymap/1 of a genre profile (industrial: kit full5, the album-1 render kit)."""
    if name not in KEYMAP_PROFILES:
        raise Error("unknown keymap profile %r (known: %s)" % (name, ", ".join(sorted(KEYMAP_PROFILES))))
    return json.loads(manifest_text(KEYMAP_PROFILES[name], manifest))


def lead_from_map(c, manifest=None):
    """MG-3684: contract lead "map": (lane, lead_map record) from the pinned industrial lead-lane map. An unknown or
    absent title is an Error (its lead stays unscored), never a guessed lane."""
    title = c.get("title", "")
    if c.get("dialect") != "industrial":
        raise Error("lead_map: industrial only (the map covers the industrial titles)")
    if not (isinstance(title, str) and len(title) == 3 and title.isdigit()):
        raise Error("lead_map: title must be three digits")
    text = manifest_text(LEAD_MAP_ID, manifest)
    lines = text.split("\n")
    if lines[0] != "title\tlane\tsource_sha256\treason":
        raise Error("lead_map: unexpected header")
    rows = {f[0]: f for f in (line.split("\t") for line in lines[1:] if line)}
    record = dict(title=title, map_sha256=ev.bytes_hash(text.encode("utf-8")))
    if title not in rows:
        raise Error("lead_map: title %s absent (unscored)" % title)
    if rows[title][1] == "unknown":
        raise Error(LEAD_UNKNOWN)
    record.update(lane=rows[title][1], state="mapped", source_sha256=rows[title][2])
    return rows[title][1], record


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


def parent_provenance(c, folder, exe, parent, require):
    """MG-3686: the parent's provenance class. historical: the parent pair is O's (O's provenance is the historical
    V1->V2 record); forward: the contract's parent "provenance" record, checked by `factory provenance check` (the
    hashing stays in C++); legacy_step_record: a step id outside the factory cohort; missing otherwise. A record that does
    not credit the parent pair is refused (provenance_mismatch). A missing record is refused (provenance_missing) for a
    factory-cohort parent or with --require-provenance; otherwise it is reported, never blocking."""
    par, orig = c["parent"], c["original"]
    if all(par[p]["sha256"] == orig[p]["sha256"] for p in ("source", "midi")):
        return {"class": "historical", "code": None, "record_sha256": None}
    if par.get("provenance"):
        path = (folder / par["provenance"]).resolve()
        if not path.is_file():
            raise Error("provenance_missing: the parent's provenance record is missing: %s" % path.name)
        p = subprocess.run([str(exe), "factory", "provenance", "check", str(path), "--chart", str(parent["source"]),
                            "--midi", str(parent["midi"]), "--json"], capture_output=True, timeout=300,
                           stdin=subprocess.DEVNULL)
        if p.returncode not in (0, 5):
            raise Error("reader failed: " + (p.stdout + p.stderr).decode(errors="replace")[:300])
        r = json.loads(p.stdout.decode())
        if p.returncode == 5:
            raise Error("provenance_mismatch: %s (%s)" % (r["code"], r["message"]))
        return {"class": "forward", "code": None, "record_sha256": r["record_sha256"]}
    if par.get("cohort") == "factory" or require:
        raise Error("provenance_missing: the parent is not O and names no provenance record")
    return {"class": "legacy_step_record" if par.get("id") else "missing", "code": None, "record_sha256": None}


def target_check(contract_path, bin_dir, rules, plan=None, hook_check=None):
    """MG-3715: `midigenesis target check` (the graded CHART, decision 271) on O and the final chart with the contract's
    dialect. Runs outside accept() and verdict(), so the rule code hashes stay unchanged. A run error raises."""
    c = json.loads(contract_path.read_text(encoding="utf-8"))
    o = pinned(contract_path.parent, c["original"], "original")
    final = pinned(contract_path.parent, c["final"], "final")
    cmd = [str(Path(bin_dir) / "midigenesis.exe"), "target", "check", str(o["source"]), str(final["source"]),
           "--dialect", c["dialect"], "--rules", str(rules), "--json"]
    cmd += ["--plan", str(plan)] if plan else []
    cmd += ["--hook-check", str(hook_check)] if hook_check else []
    p = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8")
    if p.returncode not in (0, 5):
        raise Error("target check failed (exit %d): %s" % (p.returncode, p.stderr.strip()))
    return json.loads(p.stdout)


def contract_provenance(contract_path, bin_dir, require=False, historical=None):
    """MG-3686: parent_provenance() for a contract file (paths relative to it; the parent pair is pinned first). With
    historical (an mg.provenance.historical/1 record) an O parent carries the contract title's entry, or "not_listed"."""
    contract_path = Path(contract_path).resolve()
    c = json.loads(contract_path.read_text(encoding="utf-8"))
    if not isinstance(c.get("parent"), dict) or not isinstance(c.get("original"), dict):
        raise Error("contract needs parent and original")
    parent = pinned(contract_path.parent, c["parent"], "parent")
    pinned(contract_path.parent, c["original"], "original")
    prov = parent_provenance(c, contract_path.parent, Path(bin_dir) / "midigenesis.exe", parent, require)
    if historical is not None and prov["class"] == "historical":
        if historical.get("schema") != "mg.provenance.historical/1":
            raise Error("--historical is not an mg.provenance.historical/1 record")
        prov["historical"] = next((t for t in historical.get("titles", []) if t.get("title") == c.get("title")), "not_listed")
        prov["historical_record_sha256"] = historical.get("sha256")
    return prov


def run(exe, args, timeout=300):
    p = subprocess.run([str(exe)] + [str(a) for a in args], capture_output=True, timeout=timeout, stdin=subprocess.DEVNULL)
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


def count_changed(final_notes, ref_notes):
    """Lanes whose note count differs between two lanes() maps (decision 171)."""
    return sorted(l for l in set(final_notes) | set(ref_notes) if len(final_notes.get(l, [])) != len(ref_notes.get(l, [])))


def category(final_raw, parent_raw):
    """Decision 181 through the single definition (review_evidence.category_181_record): notes added and removed
    against the parent, counted gross by event pairing, so one addition and one removal never cancel; ties that
    pair_events leaves unpaired are "171-ambiguous" (R8-9, the same rule the review runner uses)."""
    return dict(ev.category_181_events(ev.note_events(parent_raw), ev.note_events(final_raw)), matcher=ev.MATCH_EDIT)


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


def studio_path(studio, bin_dir):
    """midigenesis_studio_core: --studio, then MG_STUDIO, then --bin-dir (with .exe when that file exists)."""
    found = studio or os.environ.get("MG_STUDIO") or Path(bin_dir) / "midigenesis_studio_core.exe"
    return found if Path(found).exists() or Path(found).suffix != ".exe" else Path(found).with_suffix("")


def cells_of(n, attack):
    """The audibility cell of one below-floor note (MG-3628 T014): track, key, velocity and cc7/cc11 at its attack."""
    e = attack.get((n["track"], n["tick"], n["key"], n["velocity"]), {})
    return dict(track=n["track"], key=n["key"], velocity=n["velocity"], cc7=e.get("cc7"), cc11=e.get("cc11"))


def receipt_build(named, studio, bin_dir):
    """MG-3628 T014: the build whose receipts count: --receipt-build when given, else the sha256 of the studio program
    this run uses (a receipt pinned to another probe binary never counts). None when neither exists."""
    if named:
        return named
    path = studio_path(studio, bin_dir)
    return sha(path) if path is not None and Path(path).is_file() else None


def proven_of(completed):
    """The key cells an MG-3608 `studio audibility check --keys` run proved (as review_evidence.audibility_cells reads them)."""
    try:
        doc = json.loads(completed.stdout)
    except (TypeError, ValueError):
        return set()
    return {ev.cell_key(r) for r in doc.get("result", doc).get("keys", []) if r.get("status") == "proven"}


def sound_product(final_raw, parent_raw, o_raw, chain_raws, keymap, proven, report_only, studio):
    """MG-3678: `studio sound check` (the product's decisions 140 and 141) on the same inputs and proven cells. Returns
    the mg.sound.check/1 result, or None when the program is missing or fails."""
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        files = []
        for i, raw in enumerate([final_raw, parent_raw, o_raw, o_raw] + list(chain_raws)):
            files.append(tmp / ("%d.mid" % i))
            files[-1].write_bytes(raw)
        # chain: O first, then the steps up to (not including) the parent, as silent_new's chain
        args = [str(studio), "studio", "sound", "check", str(files[0])] + [str(f) for f in files[3:]]
        args += ["--parent", str(files[1]), "--original", str(files[2])]
        if keymap is not None:
            (tmp / "keymap.json").write_text(json.dumps(keymap), encoding="utf-8")
            args += ["--keymap", str(tmp / "keymap.json")]
        (tmp / "proven.json").write_text(json.dumps([dict(zip(("track", "key", "velocity", "cc7", "cc11", "gate_ticks"), c))
                                                     for c in sorted(proven, key=str)]), encoding="utf-8")
        args += ["--proven", str(tmp / "proven.json")] + (["--report-only"] if report_only else [])
        try:
            p = subprocess.run(args + ["--json"], capture_output=True, timeout=300, stdin=subprocess.DEVNULL)
            doc = json.loads(p.stdout) if p.returncode == 0 else None
        except (OSError, ValueError, subprocess.SubprocessError):
            doc = None
    return None if doc is None else doc.get("result", doc)


def sound_parity(u, lengths, product):
    """MG-3678: the fields where the product and the review scripts (the parity oracle) differ; [] when they agree.
    Every field of both sections is compared, except the receipt summary only silent_with_receipts adds."""
    if product is None:
        return ["program missing or failed"]
    norm = lambda x: json.loads(json.dumps(x))
    diff = []
    if u is not None:
        mine = product.get("silent") or {}
        diff += ["silent." + k for k in sorted((set(u) | set(mine)) - {"receipts"}) if norm(u.get(k)) != mine.get(k)]
    elif product.get("silent") is not None:
        diff.append("silent (measured without a keymap)")
    mine = product.get("lengths") or {}
    diff += ["lengths." + k for k in sorted(set(lengths) | set(mine)) if norm(lengths.get(k)) != mine.get(k)]
    return diff


def guard_sections(final_raw, parent_raw, o_raw, chain_raws, track, title, bin_dir, keymap=None, silent_report_only=False,
                   receipts=None, setup=None, studio=None, runner=None, register=None, harmony=None, legato=None):
    """The decision-154 guard sections of one final pair against O, shared by single acceptance and the MG-3641 batch
    (one implementation, so both write the same bytes). Returns (sections as the verdict writes them, raw results).
    chain_raws: the MIDI bytes of the steps between O and the parent, in real parent-chain order.
    MG-3678: the silent and length sections also run in the product (`studio sound check`); the review scripts stay the
    parity oracle, and a disagreement or a missing program makes the verdict inconclusive (sound parity mismatch)."""
    reg = ev.register_check(final_raw, o_raw, register)
    hd = ev.harmony_drift(final_raw, o_raw, track, harmony)
    lg = ev.legato_check(final_raw, o_raw, legato)
    out = dict(register={k: reg[k] for k in ("rule", "lanes", "codes", "flagged", "missing_lanes", "blocking")},
               harmony_drift={k: hd[k] for k in ("rule", "scale", "lanes", "flagged", "codes", "rules", "blocking",
                                                 "bass_line", "bass_line_provenance", "missing_lanes")},
               legato={k: lg[k] for k in ("rule", "lanes", "flagged", "codes", "rules", "missing_lanes", "blocking")})
    studio = studio_path(studio, bin_dir)
    u, proven, asked = None, set(), []

    def capture(*a, **k):   # the key receipts silent_with_receipts asks for, so the product gets the same proven cells
        done = (runner or subprocess.run)(*a, **k)
        asked.append(done)
        return done
    if keymap is not None:
        u = ev.silent_with_receipts(keymap, final_raw, parent_raw, o_raw, silent_report_only, title, receipts, studio,
                                    setup, capture, [o_raw] + list(chain_raws))
        for done in asked:
            proven |= proven_of(done)
        u["unclearable"] = ev.controller_unclearable(u)   # MG-3678 amendment 001: reported, never clears
        out["silent"] = {k: u[k] for k in ("blocking_total", "split", "silent_new", "unknown_new", "unresolved_new",
                                           "resolved_by_group_bound", "lanes", "unknown_lanes",
                                           "unresolved_lanes", "codes", "rule", "keymap_sha256", "keymap_sources",
                                           "pairing", "blocking", "receipts", "unclearable")}
        out["silent"]["matcher"] = ev.MATCH_EDIT   # MG-3676: silent_new pairs by pair_events (edit-2tick v1)
    else:
        out["silent"] = "not measured (no keymap supplied)"
    # Decision 141: note lengths against O's shortest per lane; a gate receipt clears a cell, else the title is pending.
    lengths = ev.length_check(final_raw, o_raw, silent_report_only, keymap=keymap)
    if lengths["cells"] and receipts is not None:
        gates, _ = ev.audibility_cells(lengths["cells"], title, receipts, studio, setup, runner)
        proven |= gates
        lengths = ev.length_check(final_raw, o_raw, silent_report_only, gates, keymap)
    out["lengths"] = {k: lengths[k] for k in ("rule", "below", "exempt_one_tick", "lanes", "codes", "blocking")}
    product = sound_product(final_raw, parent_raw, o_raw, chain_raws, keymap, proven, silent_report_only, studio)
    diff = sound_parity(u, lengths, product)
    check = dict(source="product", command="studio sound check", parity="match" if not diff else "mismatch",
                 mismatched=diff, status=(product or {}).get("status", "unknown"),
                 keymap_sha256=None if keymap is None else (product or {}).get("keymap_sha256"))
    if keymap is None:
        check["reason"] = "no keymap: sound pending, never a pass"
    if isinstance(out["silent"], dict):
        out["silent"].update(source="product", parity=check["parity"])
    out["lengths"].update(source="product", parity=check["parity"], keymap_sha256=check["keymap_sha256"])
    out["sound_check"] = check
    return out, dict(register=reg, harmony_drift=hd, legato=lg, silent=u, lengths=lengths, sound_check=check)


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
    # Decision 184: registration time no longer grandfathers; it is reported beside the step for audit.
    return dict(row, utc=record["utc"], source="step_record",
                registered_before_since=when <= datetime.strptime(E1_SINCE, UTC_FORMAT))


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
            "hook_161": (hookmap is not None, False),
            "velocity_3628": (True, False),   # MG-3628 T014: the sound decision only, never a verdict cause
            "VRO_242": (True, True)}           # MG-3702: the goal reads the official CHART


def accept(contract_path, bin_dir, keymap=None, silent_report_only=False, receipts=None, setup=None, studio=None,
           runner=None, edit_sizes=True, register=None, harmony=None, revoked=None, legato=None, e1=None,
           grandfathered=(), hookmap=None, receipt_build_sha=None, parents=None):
    contract_path = Path(contract_path).resolve()
    return verdict(json.loads(contract_path.read_text(encoding="utf-8")), contract_path.parent, bin_dir, keymap,
                   silent_report_only, receipts, setup, studio, runner, edit_sizes, register, harmony, revoked, legato,
                   e1, grandfathered, hookmap, receipt_build_sha=receipt_build_sha, parents=parents)


def verdict(c, folder, bin_dir, keymap=None, silent_report_only=False, receipts=None, setup=None, studio=None,
            runner=None, edit_sizes=True, register=None, harmony=None, revoked=None, legato=None, e1=None,
            grandfathered=(), hookmap=None, scored=None, guards=None, cache=None, receipt_build_sha=None, parents=None):
    """The strict verdict of one contract (folder: where its paths resolve). The MG-3641 batch calls this same code
    per candidate (decision 146), passing what it already has: scored ((source sha, midi sha) -> the scorer's suggest
    document from its one score-batch start), guards (the guard_sections result for these bytes) and cache (analyze
    --all results by MIDI sha, shared across candidates, with a start count)."""
    if c.get("schema") != "mg.accept.contract/1":
        raise Error("contract schema must be mg.accept.contract/1")
    for k in ("title", "weights", "dialect", "lead"):
        if not isinstance(c.get(k), str) or not c[k]:
            raise Error("contract needs " + k)
    lead_map = None
    if c["lead"] == "map":   # MG-3684: the lane comes from the pinned industrial lead-lane map
        lane, lead_map = lead_from_map(c)
        c = dict(c, lead=lane)
    exe = Path(bin_dir) / "midigenesis.exe"
    files = {k: pinned(folder, c.get(k), k) for k in ("final", "parent", "original")}
    steps = [pinned(folder, ref, "chain step %d" % k) for k, ref in enumerate(c.get("chain", []))]

    def score(pair):
        key = (sha(pair["source"]), sha(pair["midi"]))
        return (scored or {}).get(key) or suggest(exe, c, pair)

    def known_set(midi, track, moves=None):
        if cache is None:
            return analyze_known(exe, c, midi, track, moves)
        key = (sha(midi), track)
        if key not in cache["analyze"]:
            m = {}
            cache["analyze"][key] = (analyze_known(exe, c, midi, track, m), m.get("scorer"))
            cache["starts"] += 1
        found, n = cache["analyze"][key]
        if moves is not None and n is not None:
            moves["scorer"] = n
        return set(found)
    step_ids = [ref.get("id", "chain step %d" % k) for k, ref in enumerate(c.get("chain", []))]
    # MG-3702 (decision 243 check): O first. An O the scorer refuses (hard gate, parse) gives the title an
    # "inconclusive" verdict whose official reading is "not computed (O not scorable: <reason>)", never an error.
    try:
        s_o = score(files["original"])
    except Error as e:
        return o_unscorable(c, exe, files, o_reason(str(e)), score, parents, rule_modes(
            keymap, silent_report_only, revoked, register, harmony, legato,
            not ((e1 or {}).get("report_only") or ev.E1_RULE["report_only"]), hookmap), grandfathered, lead_map)
    s = {k: s_o if k == "original" else score(v) for k, v in files.items()}
    out = dict(schema="mg.accept.verdict/1", title=c["title"], reader_sha256=sha(exe),
               hashes={k: {p: sha(v[p]) for p in v} for k, v in files.items()},
               scores={k: dict(chart=v["chart"]["score"], midi=v["midi"]["score"]) for k, v in s.items()},
               hook="not judged (report-only, decision 136)", scope="report-only (decision 131)")
    if lead_map is not None:
        out["lead_map"] = lead_map
    causes, inconclusive = [], []
    for k, v in s.items():
        if not v.get("verified") or not v.get("hard_gate"):
            inconclusive.append("%s: not verified or failed the hard gate" % k)
    if len({v["track"] for v in s.values()}) != 1:
        inconclusive.append("lead track differs: %s" % sorted({v["track"] for v in s.values()}))
    track = s["final"]["track"]
    moves = {k: {} for k in files}
    full = {k: known_set(files[k]["midi"], track, moves[k]) for k in files}
    notes = {k: lanes(files[k]["midi"]) for k in files}
    records = []
    for ref in ("parent", "original"):                       # 10A: two records, never a sum of step deltas
        d = {side: s["final"][side]["score"] - s[ref][side]["score"] for side in ("chart", "midi")}
        terms = {side: sorted(set(s["final"][side]["known"]) ^ set(s[ref][side]["known"])) for side in ("chart", "midi")}
        full_diff = sorted(full["final"] ^ full[ref])
        n_final, n_ref = notes["final"], notes[ref]
        counts = count_changed(n_final[0], n_ref[0])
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
    label = category(files["final"]["midi"].read_bytes(), files[records[0]["reference"]]["midi"].read_bytes())
    out["category"], out["category_added"], out["category_removed"] = label["category"], label["added"], label["removed"]
    out["category_matcher"] = label["matcher"]   # MG-3676
    # The real parent chain, O first: every step against its own parent (lead reproof method).
    walk = [("O", files["original"])] + list(zip(step_ids, steps))
    if out["hashes"]["parent"] != out["hashes"]["original"]:
        walk.append(("parent", files["parent"]))
    walk.append(("final", files["final"]))
    walked = {"O": s["original"], "parent": s["parent"], "final": s["final"]}
    walk_files = dict(walk)
    chain_rows, first_fail = [], None
    for (prev_id, _), (cur_id, cur) in zip(walk, walk[1:]):
        sc = walked.get(cur_id) or score(cur)
        walked[cur_id] = sc
        prev = walked[prev_id]
        d = {side: sc[side]["score"] - prev[side]["score"] for side in ("chart", "midi")}
        known = full.get(cur_id) if cur_id in ("parent", "final") else known_set(cur["midi"], track)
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
    # MG-3702: the goal compares the official CHART (velocity_range held at O); the gain records above stay raw.
    # Without --parents O is not checked against the registered list: no official reading, never an official crossing.
    o_reg = registered_o(parents, c["title"], out["hashes"]["original"])
    off = official_reading(s["final"], s["original"], c["final"].get("id"), out["reader_sha256"],
                           registration(c["final"], files["final"]["midi"], grandfathered)["status"], o_reg["checked"])
    off["o_registered"] = o_reg
    out["official"] = off
    if off["chart"] is None:
        causes.append("CHART official reading not computed (O not checked: give --parents); raw %.15f" % off["raw_chart"])
    elif not off["above_goal"]:
        causes.append("CHART %.15f is not above %.2f" % (off["chart"], GOAL) if off["chart"] == off["raw_chart"] else
                      "CHART %.15f is not above %.2f (official reading, velocity_range held at O; raw %.15f)"
                      % (off["chart"], GOAL, off["raw_chart"]))
    if c.get("recorded"):
        out["recorded_match"] = {k: abs(c["recorded"][k] - s["final"][k]["score"]) <= 1e-12 for k in c["recorded"]}
    # RG7 register guard (owner ruling "Guard, accept <90"): blocking unless the rule says report_only.
    raw = {k: files[k]["midi"].read_bytes() for k in files}
    sections, g = guards or guard_sections(
        raw["final"], raw["parent"], raw["original"], [step["midi"].read_bytes() for step in steps], track, c["title"],
        bin_dir, keymap, silent_report_only, receipts, setup, studio, runner, register, harmony, legato)
    reg, hd, lg, u, lengths = g["register"], g["harmony_drift"], g["legato"], g["silent"], g["lengths"]
    out["register"] = sections["register"]
    # MG-3678: the product's sound check must agree with the review scripts (parity oracle) on every field.
    sc = g.get("sound_check")
    if sc is not None and sc["parity"] != "match":
        inconclusive.append("sound parity mismatch (MG-3678): %s" % ", ".join(sc["mismatched"][:8]))
    out["sound_check"] = sections.get("sound_check")
    if reg["blocking"]:
        causes.append("%s (RG7): %s" % (", ".join(reg["codes"]), {k: "shift %+g, out %d/%d" % (
            reg["lanes"][k]["shift"], reg["lanes"][k]["out"], reg["lanes"][k]["total"]) for k in reg["flagged"]}))
    # Decision 154: HD1, pcset30 and bass_line (harmony drift) and legato and held_ratio block unless report only.
    out["harmony_drift"] = sections["harmony_drift"]
    show = lambda k: ("codes %s, new pc %d/%d, same interval %+d on share %r" % (
        hd["lanes"][k]["codes"], hd["lanes"][k]["new_pc"], hd["lanes"][k]["notes"], hd["lanes"][k]["same_interval"],
        hd["lanes"][k]["same_interval_share"]) if k in hd["lanes"] else "") + (
        " bass_line changed %d of %d lowest" % (hd["bass_line"][k]["changed"], hd["bass_line"][k]["lowest"])
        if hd["bass_line"].get(k, {}).get("changed") else "")
    for name, r in hd["rules"].items():
        if r["blocking"]:
            causes.append("%s (%s): %s" % (name, ", ".join(r["codes"]), {k: show(k) for k in r["lanes"]}))
    out["legato"] = sections["legato"]
    for name, r in lg["rules"].items():
        if r["blocking"]:
            causes.append("%s (%s): %s" % (name, ", ".join(r["codes"]), {k: "held x%r%s" % (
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
        map=dict(name=hookmap["name"], sha256=hookmap["sha256"]), matcher=ev.MATCH_HOOK)
    out["rule_hashes"] = rule_hashes(rule_modes(keymap, silent_report_only, revoked, register, harmony, legato,
                                                e["blocking_mode"], hookmap), grandfathered)
    low = []
    for lane, final_notes in notes["final"][0].items():
        floors = [min(n[3] for n in notes[r][0][lane]) for r in ("parent", "original") if notes[r][0].get(lane)]
        if floors and final_notes:
            low += [dict(track=lane, tick=n[0], key=n[2], velocity=n[3]) for n in final_notes if n[3] < min(floors)]
    # MG-3628 T014: a below-floor velocity cell clears only on an exact receipt match (ev.velocity_receipts).
    attack = {(e["track_name"], e["onset"], e["pitch"], e["velocity"]): e for e in ev.note_events(raw["final"])}
    cells = {}
    for n in low:
        cell = cells_of(n, attack)
        cells.setdefault(ev.cell_key(cell), cell)
    vr = ev.velocity_receipts(list(cells.values()), c["title"], receipts, studio_path(studio, bin_dir), setup, keymap,
                              receipt_build(receipt_build_sha, studio, bin_dir), runner) if low else None
    left = [n for n in low if vr is None or ev.cell_key(cells_of(n, attack)) not in set(vr["cleared"])]
    out["sound"] = dict(decision="not_required" if not low else "pending" if left else "proven",
                        notes_below_lane_minimum=len(low), uncleared=len(left), first=left[:5] or low[:5],
                        why="no note below the parent or O lane minimum" if not low else
                        "needs MG-3608 receipts" if left else "every below-floor cell has an exact passing receipt",
                        rule=ev.VELOCITY_RULE)
    if vr is not None:
        out["sound"]["receipts"] = dict(asked=vr["asked"], cleared=len(vr["cleared"]), receipt_sha256=vr["receipt_sha256"],
                                        build=vr["build"], kit=vr["kit"], mix=vr["mix"], keymap_sha256=vr["keymap_sha256"],
                                        refused=vr["refused"][:10],
                                        unclearable=dict(reason="controller state", count=len(vr["unclearable"]),
                                                         cells=vr["unclearable"][:10]))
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
    out["witness"] = witness(out, dict(register=reg, harmony_drift=hd, legato=lg, silent=u, lengths=lengths), e,
                             (hd["rule"], lg["rule"], reg["rule"]))
    return out


# MG-3641 joint witness (eng-r7-p2, lead decisions R-W1 and the count-guard rule; report only, never read by a verdict).
# Each margin: {observed, limit, comparator, boundary, slack, unit, at_bound, passes, status}. slack is signed and > 0
# strictly inside the pass region; at_bound is slack == 0 after the guard's own rounding; passes is the guard's own
# result, never re-derived from slack. boundary: inclusive (exactly at the limit passes), exclusive (exactly at the limit
# fails), count (passes only at zero violations; no slack, never binding) or exact (set equality).
WITNESS_TOLERANCE = dict(version=1, normalised=0.01, held_ratio=0.01, gain=0.0,
                         note="binding = smallest normalised slack plus this tolerance; reporting only")
WITNESS_SCALE = dict(E1=0.2, RG7=7.0, HD1=0.5, pcset30=0.30, held_ratio=1.25, gain=1.0, goal=1.0)
WITNESS_ORDER = ("RG7", "HD1", "pcset30", "bass_line", "legato", "held_ratio", "length", "silent", "E1",
                     "gain", "goal", "terms")


def margin(observed, limit, comparator, boundary, slack, unit, passes, status, **extra):
    # Exclusive limits keep full precision, so zero slack means exactly at the limit, which fails; at_bound is never
    # reported beside passes there. Inclusive slack is rounded to 12 decimals, the guards' own precision.
    if slack is not None and boundary != "exclusive":
        slack = round(slack, 12)
    at_bound = slack == 0 and not (boundary == "exclusive" and passes) if slack is not None else False
    return dict(observed=observed, limit=limit, comparator=comparator, boundary=boundary, slack=slack, unit=unit,
                at_bound=at_bound, passes=passes, status=status, **extra)


def witness(v, g, e, rules):
    """The 20 witness fields (eng-r6-c3 #20-#39 as amended by eng-r7-p2) of one verdict."""
    hd_rule, lg_rule, reg_rule = rules
    reg, hd, lg, u, n = g["register"], g["harmony_drift"], g["legato"], g["silent"], g["lengths"]
    mode = lambda blocking_mode, ok: "proven" if ok and blocking_mode else "failed" if not ok and blocking_mode else "heuristic"
    m, status = {}, {}
    # E1: inclusive, an exact -max_drop passes. With E1_RULE["tolerance"] the guard compares the unrounded delta
    # with -max_drop - tolerance; without it, the delta rounded to 12 decimals with -max_drop.
    lim, tol = -e["rule"]["max_drop"], e["rule"].get("tolerance")
    m["E1"] = [margin(e["delta"], lim, ("fail if final - O < %g - %g" % (lim, tol)) if tol is not None else
                      "fail if round(final - O, 12) < %g" % lim, "inclusive",
                      None if e["delta"] is None else e["final"]["norm"] - e["o"]["norm"] - lim, "normalised entropy",
                      e["outcome"] != "fail",
                      "missing" if e["delta"] is None else mode(e["blocking_mode"], e["outcome"] != "fail"),
                      lane=v["e1"]["lead"], bits=dict(final=e["final"]["bits"], o=e["o"]["bits"]),
                      registration=v["e1"]["registration"]["status"], flags=v["e1"]["flags"], tolerance=tol)]
    # RG7 (inclusive): every note within [o_min - margin, o_max + margin] and |median shift| <= max_median_shift.
    rows, k7, md = [], reg_rule["margin"], reg_rule["max_median_shift"]
    for lane, r in sorted(reg["lanes"].items()):
        if r["o_min"] is None:
            rows.append(margin(None, None, "lane not in O", "inclusive", None, "semitones", True, "missing", lane=lane))
            continue
        ok = not r["codes"]
        st = mode(not reg_rule["report_only"], ok)
        rows += [margin(r["cand_min"], r["o_min"] - k7, "fail if a note < o_min - %d" % k7, "inclusive",
                        r["cand_min"] - (r["o_min"] - k7), "semitones", r["cand_min"] >= r["o_min"] - k7, st, lane=lane, side="low"),
                 margin(r["cand_max"], r["o_max"] + k7, "fail if a note > o_max + %d" % k7, "inclusive",
                        r["o_max"] + k7 - r["cand_max"], "semitones", r["cand_max"] <= r["o_max"] + k7, st, lane=lane, side="high"),
                 margin(r["shift"], md, "fail if |median shift| > %g" % md, "inclusive", md - abs(r["shift"]), "semitones",
                        "register_median_shift" not in r["codes"], st, lane=lane, side="median")]
    m["RG7"] = rows
    # HD1 (inclusive at 0.5), pcset30 (exclusive at 0.30): shares of all the lane's candidate notes.
    si, pc = hd_rule["same_interval_share"], hd_rule["new_pc_limit"]
    m["HD1"] = [margin(r["same_interval_share"], si, "fail if share > %g" % si, "inclusive", si - r["same_interval_share"],
                       "share of lane notes", "harmony_same_interval" not in r["codes"],
                       mode(not hd_rule["report_only"], "harmony_same_interval" not in r["codes"]), lane=lane,
                       denominator=r["notes"]) for lane, r in sorted(hd["lanes"].items())]
    m["pcset30"] = [margin(r["new_pc_share"], pc, "fail if share >= %g" % pc, "exclusive", pc - r["new_pc_share"],
                           "share of lane notes", "harmony_pcset" not in r["codes"],
                           mode(not hd_rule["pcset30_report_only"], "harmony_pcset" not in r["codes"]), lane=lane,
                           denominator=r["notes"], unmatched=r["unmatched"]) for lane, r in sorted(hd["lanes"].items())]
    m["bass_line"] = [margin(r.get("changed", 0) + hd["lanes"].get(lane, {}).get("bass_bad_moves", 0), 0,
                             "fail if violations > 0", "count", None, "notes", not r["codes"]
                             and not hd["lanes"].get(lane, {}).get("bass_bad_moves"),
                             "failed" if r["codes"] and not hd_rule["bass_line_report_only"] else "heuristic", lane=lane,
                             provenance=hd["bass_line_provenance"]) for lane, r in sorted(hd["bass_line"].items())]
    m["legato"] = [margin(r["longer_than_o"], 0, "fail if a paired note is longer than O's", "count", None, "notes",
                          not r["longer_than_o"], mode(not lg_rule["stretch_report_only"], not r["longer_than_o"]), lane=lane,
                          largest_stretch=r["largest_stretch"]) for lane, r in sorted(lg["lanes"].items()) if "longer_than_o" in r]
    hr = lg_rule["ratio_limit"]
    m["held_ratio"] = [margin(r["ratio"], hr, "fail if held / held_o > %g" % hr, "inclusive",
                              None if r["ratio"] is None else hr - r["ratio"], "ratio", "legato_ratio" not in r["codes"],
                              "missing" if r["ratio"] is None else mode(not lg_rule["ratio_report_only"], "legato_ratio" not in r["codes"]),
                              lane=lane) for lane, r in sorted(lg["lanes"].items())]
    # length_141: lanes listed only when a note is at or below O's shortest - 1; others are strictly inside.
    m["length"] = [margin(r["cand_min"], r["o_min"] - 1, "pending if a note < o_min - 1 (exactly 1 tick short is exempt)",
                          "inclusive", r["cand_min"] - (r["o_min"] - 1), "ticks", not r["below"],
                          "pending" if r["below"] else "proven", lane=lane) for lane, r in sorted(n["lanes"].items())]
    m["silent"] = [] if u is None else [margin(u["blocking_total"], 0, "pending if silent, unknown or unresolved > 0",
                                               "count", None, "notes", not u["refused"],
                                               "pending" if u["refused"] else "heuristic" if u["codes"] else "proven")]
    gains = []
    for r in v["records"]:
        for side in ("chart", "midi"):
            d = r["delta"][side]
            gains.append(margin(repr(d), repr(FLOOR), "fail if not delta > %g" % FLOOR, "exclusive", d - FLOOR, "score",
                                d > FLOOR, mode(True, d > FLOOR), reference=r["reference"], side=side))
    m["gain"] = gains
    chart = v["official"]["chart"] if "official" in v else v["scores"]["final"]["chart"]   # MG-3702
    m["goal"] = [margin(None, repr(GOAL), "fail if not official chart > %g (not computed: O not checked)" % GOAL,
                        "exclusive", None, "score", False, "missing") if chart is None else
                 margin(repr(chart), repr(GOAL), "fail if not chart > %g" % GOAL, "exclusive", chart - GOAL, "score",
                        chart > GOAL, mode(True, chart > GOAL))]
    o_rec = next(r for r in v["records"] if r["reference"] == "original")
    same = not o_rec["full_terms_changed"] and not any(o_rec["terms_changed"].values())
    m["terms"] = [margin(same, True, "inconclusive if the known term sets differ from O", "exact", None, "set", same,
                         "proven" if same else "failed", differ=dict(o_rec["terms_changed"], full=o_rec["full_terms_changed"]))]
    # guard_status: five states; a guard with no row (no lane judged) is missing.
    rank = ("failed", "pending", "missing", "heuristic", "proven")
    for name in WITNESS_ORDER:
        states = [x["status"] for x in m[name]]
        status[name] = next((s for s in rank if s in states), "proven" if name == "length" else "missing")
    failed = [k for k in WITNESS_ORDER if status[k] == "failed"]
    scale = dict(WITNESS_SCALE, length=None)
    slacks = {}
    for name in ("E1", "RG7", "HD1", "pcset30", "held_ratio", "gain", "goal"):
        vals = [x["slack"] / scale[name] for x in m[name] if x["slack"] is not None and x["passes"]
                and x["status"] == "proven"]
        if vals:
            slacks[name] = min(vals)
    for x in m["length"]:
        if x["passes"]:
            slacks["length"] = min(slacks.get("length", 1.0), x["slack"] / max(1, x["limit"] + 1))
    least = min(slacks.values()) if slacks else None
    tol = lambda k: WITNESS_TOLERANCE["gain"] if k == "gain" else WITNESS_TOLERANCE["normalised"]
    binding = failed or sorted(k for k, s in slacks.items() if s <= least + tol(k))
    first = next((k for k in WITNESS_ORDER if status[k] in ("failed", "pending", "missing")), None)
    w = dict(candidate=v["hashes"]["final"], parent=dict(v["hashes"]["parent"],
             parent_is_O=v["hashes"]["parent"] == v["hashes"]["original"]), original=v["hashes"]["original"],
             reader_sha256=v["reader_sha256"], rules_stamp=v["rules_stamp"], rule_hashes=v["rule_hashes"], margins=m,
             guard_status=status, binding_guards=binding, binding_kind="failing" if failed else "least_slack",
             normalised_slack=slacks, binding_tolerance=WITNESS_TOLERANCE, first_unresolved_guard=first,
             category=v["category"], category_added=v.get("category_added"),
             category_removed=v.get("category_removed"),
             category_basis="review_evidence.category_181_record, gross added and removed notes by event pairing "
                            "against the parent")
    pins = dict({k: w[k] for k in ("candidate", "parent", "original", "reader_sha256", "rules_stamp", "rule_hashes")},
                limits={k: [(x["comparator"], x["limit"]) for x in rows] for k, rows in m.items()})
    w["id"] = ev.fingerprint(pins)
    return w


def load_parents(path):
    """MG-3702: parents.json (a list of {id, source_sha256, midi_sha256, ...}) as rows by id, with its name and sha256."""
    if path is None:
        return None
    rows = json.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(rows, list) or not all(isinstance(r, dict) and isinstance(r.get("id"), str) for r in rows):
        raise Error("parents list %s is not a list of rows with an id" % Path(path).name)
    return dict(rows={r["id"]: r for r in rows}, name=Path(path).name, sha256=sha(path))


def o_reason(text):
    """MG-3702: a short reason from the scorer's refusal of O: the hard-gate codes it names, else its first line."""
    codes = sorted({part.split('"', 1)[0] for part in text.split('"code":"')[1:]})
    if "hard gate failed" in text and codes:
        return "hard gate failed (%s)" % ", ".join(codes)
    lines = [x.strip() for x in text.replace("reader failed: ", "", 1).splitlines()
             if x.strip() and not x.strip().startswith("warning ")]   # the scorer's warnings are not the reason
    return (lines[0] if lines else "scorer refused O")[:160]


def o_unscorable(c, exe, files, reason, score, parents, modes, grandfathered=(), lead_map=None):
    """MG-3702: the verdict of a title whose O cannot be scored: inconclusive, the official reading not computed (so
    never an official crossing), the final pair's raw CHART when the scorer reads it, and the rule record."""
    try:
        raw = score(files["final"])["chart"]["score"]
    except Error:
        raw = None
    status = "not computed (O not scorable: %s)" % reason
    hashes = {k: {p: sha(v[p]) for p in v} for k, v in files.items()}
    off = dict(reading="official (decision 242: velocity_range held at O)", term=VR_TERM, raw_chart=raw, chart=None,
               status=status, vr_step=None, vr_o=None, vr_eff=None, weight=None, o_scorer_sha256=sha(exe),
               above_goal=False, record_only=None,
               o_registered=registered_o(parents, c["title"], hashes["original"]))
    hd = dict(ev.HARMONY_RULE, report_only=not modes["HD1"][1], pcset30_report_only=not modes["pcset30"][1],
              bass_line_report_only=not modes["bass_line"][1])
    lg = dict(ev.LEGATO_RULE, stretch_report_only=not modes["legato"][1], ratio_report_only=not modes["held_ratio"][1])
    out = dict(schema="mg.accept.verdict/1", title=c["title"], reader_sha256=sha(exe), hashes=hashes,
               scores=dict(final=None if raw is None else dict(chart=raw), original=None),
               hook="not judged (report-only, decision 136)", scope="report-only (decision 131)", official=off,
               causes=["O not scorable: %s" % reason], verdict="inconclusive",
               rules_stamp=stamp(hd, lg, modes["E1"][1]), rule_hashes=rule_hashes(modes, grandfathered))
    if lead_map is not None:
        out["lead_map"] = lead_map
    out["states"] = dict(strict=out["verdict"], installed="unchanged (never written here)")
    return out


def registered_o(parents, title, o_hashes):
    """MG-3702 (research's correction of item 3, relayed by the lead 2026-12-18): the official reading's O is the
    title's registered parent in parents.json (its v2), never the immediate parent. With --parents the contract's
    original must be that registered pair, matched by title id and both sha256s, else the verdict is an error. Without
    it the check is reported as not made."""
    if parents is None:
        return dict(checked=False, note="not checked (no --parents)")
    row = parents["rows"].get(title)
    if row is None:
        raise Error("title %s is not in the registered parent list %s" % (title, parents["name"]))
    if (row.get("source_sha256"), row.get("midi_sha256")) != (o_hashes["source"], o_hashes["midi"]):
        raise Error("the contract's original is not title %s's registered parent O in %s" % (title, parents["name"]))
    return dict(checked=True, id=title, parents=parents["name"], parents_sha256=parents["sha256"])


def official_reading(final_doc, o_doc, step_id=None, o_scorer_sha256=None, registration_status=None, o_checked=True):
    """MG-3702 (owner decision 242; research's rule relayed by the lead 2026-12-18): the official CHART with
    expression.velocity_range held at O: vr_eff = min(vr_step, vr_O), official = chart - w * (vr_step - vr_eff), w the
    term's weight in the scorer's own CHART terms. One-sided ("min" is research's reversible default): a widening gets
    no credit, a narrowing keeps its loss. O is the contract's original scored in this same run (o_doc). Without the
    term or its weight on either side the official CHART is the raw one ("velocity_range absent"). Two record-only
    readings sit beside it and never decide anything: decision_184 (the raw CHART, under which the eight strict steps
    were grandfathered) and cap05 (at most 0.5 points of velocity_range credit)."""
    raw = final_doc["chart"]["score"]
    ts = (final_doc["chart"].get("terms") or {}).get(VR_TERM) or {}
    to = (o_doc["chart"].get("terms") or {}).get(VR_TERM) or {}
    gf = step_id in GRANDFATHERED or registration_status == "grandfathered"
    d184 = dict(label="record-only", chart=raw, above_goal=raw > GOAL, grandfathered=gf,
                note="grandfathered (decision 184)" if gf else None)
    out = dict(reading="official (decision 242: velocity_range held at O)", term=VR_TERM, raw_chart=raw,
               o_scorer_sha256=o_scorer_sha256)
    present = all(isinstance(x.get(k), (int, float)) for x in (ts, to) for k in ("value", "weight"))
    if not present:
        cap05 = raw
        out.update(chart=raw, status="velocity_range absent", vr_step=None, vr_o=None, vr_eff=None, weight=None)
    else:
        if abs(ts["weight"] - to["weight"]) > 1e-12:
            raise Error("velocity_range weight differs between the step (%r) and O (%r)" % (ts["weight"], to["weight"]))
        w, vs, vo = ts["weight"], ts["value"], to["value"]
        eff = min(vs, vo)
        chart = raw - w * (vs - eff)
        cap05 = raw - max(0.0, w * (vs - vo) - VR_CAP05)
        out.update(chart=chart, status="held at O" if vs > vo else "not widened", vr_step=vs, vr_o=vo, vr_eff=eff,
                   weight=w)
    if not o_checked:   # research's acceptance condition: without the registered O the official reading is not made
        out.update(chart=None, status="not computed (O not checked)")
    out["above_goal"] = out["chart"] is not None and out["chart"] > GOAL
    out["record_only"] = dict(decision_184=d184, cap05=dict(label="record-only", chart=cap05, above_goal=cap05 > GOAL))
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


def e1_column(step, e1=None):
    """Decision 184: the E1 flag column of the F29 aggregate for one strict row. The eight grandfathered steps stay
    counted and read "grandfathered (E1 not applied)"; any other step shows its E1 verdict (pass, fail or unmeasured)
    with the signed drop. e1 is accept.py's "e1" block for the step, or None when no E1 measurement exists."""
    grandfathered = step in GRANDFATHERED or (e1 or {}).get("registration", {}).get("status") == "grandfathered"
    delta = (e1 or {}).get("delta")
    outcome = (e1 or {}).get("outcome") if (e1 or {}).get("outcome") in ("pass", "fail") and delta is not None else "unmeasured"
    if grandfathered:
        label = "grandfathered (E1 not applied)"
    else:
        label = "E1 %s" % outcome + ("" if outcome == "unmeasured" else " (delta %+.6f)" % delta)
    return dict(step=step, e1=label, e1_status="grandfathered" if grandfathered else outcome,
                e1_outcome=outcome, e1_delta=None if outcome == "unmeasured" else delta)


def e1_counts(columns):
    """Counts of e1_column() rows by status, for the aggregate (decision 184: these never change strict_current)."""
    return {"e1_" + k: sum(c["e1_status"] == k for c in columns) for k in ("grandfathered", "pass", "fail", "unmeasured")}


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


def batch(batch_path, bin_dir, guard_first=False, keymap=None, silent_report_only=False, receipts=None, setup=None,
          studio=None, register=None, harmony=None, legato=None, revoked=None, e1=None, grandfathered=(), hookmap=None,
          edit_sizes=True, receipt_build_sha=None, parents=None):
    """MG-3641: N candidates against one O; the guards in-process, the scorer started once (contract in
    specs/3641-mg-3641-chart-batch-scorer/contracts/score-batch.md). Each scored candidate's strict verdict is
    verdict() on the contract {final: the candidate, parent: O, original: O, no chain} (decision 146), so it equals
    accept.py's verdict and causes for that contract exactly."""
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
    # O's lead track as single acceptance takes it: from the scorer's suggest of O (one start, before the guards).
    exe = Path(bin_dir) / "midigenesis.exe"
    try:
        so_single = suggest(exe, b, o)
    except Error as e:   # MG-3702: an O the scorer refuses ends no batch; every row reads "not computed"
        return o_unscorable_batch(b, exe, o, ids, o_reason(str(e)), guard_first, start, rule_hashes(rule_modes(
            keymap, silent_report_only, revoked, register, harmony, legato,
            not ((e1 or {}).get("report_only") or ev.E1_RULE["report_only"]), hookmap), grandfathered))
    track = so_single["track"]
    o_notes = lanes(o["midi"])[0]
    # Receipts are looked up by title; the per-candidate contract needs one, so "batch" stands in when none is given.
    title = b["title"] if isinstance(b.get("title"), str) and b["title"] else "batch"
    starts = dict(probe=0)

    def runner(*a, **k):   # counts the studio probe-reader starts that --receipts causes
        starts["probe"] += 1
        return subprocess.run(*a, **k)
    records = []
    for cand_id, ref in zip(ids, cands):
        rec = dict(id=cand_id, status="error", reason=None, hashes=None, guards=None, refused_by=None, scores=None,
                   v1_terms=None, chart_v2=None, e1=None, official=None, strict=None,
                   category=None)
        try:
            files = pinned(folder, ref, "candidate " + cand_id)
            for part in files.values():
                ev.safe(part)
            rec["hashes"] = {p: sha(v) for p, v in files.items()}
            label = category(files["midi"].read_bytes(), o_raw)   # decision 181, parent = O, gross
            rec["category"], rec["category_added"], rec["category_removed"] = label["category"], label["added"], label["removed"]
            rec["category_matcher"] = label["matcher"]   # MG-3676
            sections, g = guard_sections(files["midi"].read_bytes(), o_raw, o_raw, [], track, title, bin_dir, keymap,
                                         silent_report_only, receipts, setup, studio, runner, register, harmony, legato)
            rec.update(sections)
            rec["guards"] = guard_verdicts(g)
            rec["refused_by"] = next((k for k in GUARD_ORDER if rec["guards"][k]["verdict"] == "fail"), None)
            rec["status"] = "refused" if guard_first and rec["refused_by"] else "to_score"
            rec["_files"], rec["_guards"], rec["_ref"] = files, (sections, g), ref
        except (Error, ValueError, OSError, KeyError) as e:
            rec["reason"] = str(e)
        records.append(rec)
    todo = [r for r in records if r["status"] == "to_score"]
    out = dict(schema="mg.accept.batch/1", mode="guard-first" if guard_first else "score-all", reader_sha256=sha(exe),
               lead=b["lead"], lead_track=track, dialect=b["dialect"], weights=b["weights"],
               original=dict(hashes={p: sha(v) for p, v in o.items()}, scores=None), scorer_starts=0,
               analyze_starts=0, original_starts=1)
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
        so_single.pop("elapsed_seconds", None)
        if ev.canonical(so_single) != ev.canonical(so):
            raise Error("the batch scorer's O differs from the single suggest of O")
        scored = {(sha(o["source"]), sha(o["midi"])): so}
        cache = dict(analyze={}, starts=0)
        # The analyze --all runs verdict() needs (O and each candidate), at most 4 at once, before the verdicts.
        from concurrent.futures import ThreadPoolExecutor
        need = {}
        for f in [o] + [r["_files"] for r in todo if rows.get(r["id"], {}).get("status") == "scored"]:
            need.setdefault(sha(f["midi"]), f["midi"])

        def analyze_one(midi):
            m = {}
            return analyze_known(exe, b, midi, track, m), m.get("scorer")
        with ThreadPoolExecutor(max_workers=4) as pool:
            for key, found in zip(need, pool.map(analyze_one, need.values())):
                cache["analyze"][(key, track)] = found
        cache["starts"] = len(need)
        for rec in todo:
            row = rows[rec["id"]]
            if row["status"] != "scored":
                rec.update(status="error", reason=row["reason"])
                continue
            sg = row["suggest"]
            rec.update(status="scored", scores=dict(chart=sg["chart"]["score"], midi=sg["midi"]["score"]),
                       v1_terms=dict(chart=sg["chart"]["known"], midi=sg["midi"]["known"]),
                       chart_v2=row["analysis"].get("chart_v2"), e1=row["e1"])
            # Decision 146: the strict verdict through accept.py's own code on {final: candidate, parent = original = O}.
            files, ref = rec["_files"], rec["_ref"]
            contract = dict(schema="mg.accept.contract/1", title=title, weights=b["weights"], dialect=b["dialect"],
                            lead=b["lead"], final=ref, original=b["original"],
                            parent=dict(b["original"], **({"spans": ref["spans"]} if "spans" in ref else {})))
            try:
                v = verdict(contract, folder, bin_dir, keymap, silent_report_only, receipts, setup, studio, runner,
                            edit_sizes, register, harmony, revoked, legato, e1, grandfathered, hookmap,
                            scored={**scored, (sha(files["source"]), sha(files["midi"])): sg},
                            guards=rec["_guards"], cache=cache, receipt_build_sha=receipt_build_sha, parents=parents)
                rec["official"] = v["official"]   # MG-3702: the official reading beside the row's scores
                rec["strict"] = dict(verdict=v["verdict"], causes=v["causes"], rules_stamp=v["rules_stamp"], category=v["category"],
                                     witness=v["witness"],
                                     e1_flags=v["e1"]["flags"], e1_registration=v["e1"]["registration"]["status"])
            except (Error, ValueError, OSError, KeyError) as e:
                rec["strict"] = dict(verdict="error", causes=[str(e)])
        out["analyze_starts"] = cache["starts"]
    for rec in records:
        for k in ("_files", "_guards", "_ref"):
            rec.pop(k, None)
    flags = [(harmony or {}).get(k) for k in ("report_only", "pcset30_report_only", "bass_line_report_only")] + [
        (legato or {}).get(k) for k in ("stretch_report_only", "ratio_report_only")]
    # The header stamp is the rows' strict stamp when they agree (it carries +E1); else each row's own stamp governs.
    stamps = sorted({r["strict"]["rules_stamp"] for r in records if (r.get("strict") or {}).get("rules_stamp")})
    out.update(rules_stamp=stamps[0] if len(stamps) == 1 else
               (RULES_STAMP if not any(flags) else RULES_STAMP.replace("+HD1", "")) if not stamps else "per row",
               probe_starts=starts["probe"], candidates=records,
               counts={k: sum(r["status"] == k for r in records) for k in ("scored", "refused", "error")},
               elapsed_seconds=round(time.perf_counter() - start, 3))
    return out


def o_unscorable_batch(b, exe, o, ids, reason, guard_first, start, hashes_of_rules):
    """MG-3702: a batch whose O the scorer refuses: no candidate is scored or judged, each row says why, and the batch
    output is complete (exit 0), so a run over many titles carries on."""
    import time
    status = "not computed (O not scorable: %s)" % reason
    rows = [dict(id=i, status="o_not_scorable", reason="O not scorable: %s" % reason,
                 official=dict(status=status, chart=None, above_goal=False),
                 strict=dict(verdict="inconclusive", causes=["O not scorable: %s" % reason])) for i in ids]
    return dict(schema="mg.accept.batch/1", mode="guard-first" if guard_first else "score-all", reader_sha256=sha(exe),
                lead=b["lead"], dialect=b["dialect"], weights=b["weights"],
                original=dict(hashes={p: sha(v) for p, v in o.items()}, scores=None, not_scorable=reason),
                scorer_starts=0, analyze_starts=0, original_starts=1, rules_stamp=RULES_STAMP,
                rule_hashes=hashes_of_rules, candidates=rows,
                counts=dict(scored=0, refused=0, error=0, o_not_scorable=len(rows)),
                elapsed_seconds=round(time.perf_counter() - start, 3))


def rule_table():
    """Rule id -> the functions that implement it (128-142 and chain_revoked live in accept() and verdict())."""
    return {"128-142": [accept, verdict, pinned, suggest, analyze_known, lanes, count_changed, source_bytes], "chain_revoked": [accept, verdict],
            "RG7": [ev.register_check, ev.pitched_lanes], "HD1": [ev.harmony_drift], "pcset30": [ev.harmony_drift],
            "bass_line": [ev.harmony_drift], "legato": [ev.legato_check], "held_ratio": [ev.legato_check],
            "E1": [ev.entropy_check, registration, suggest, analyze_known, moving_intervals],
            "silent_140": [ev.silent_new, ev.silent_with_receipts], "lengths_141": [ev.length_check],
            "hook_161": [ev.lead_top_line, ev.hook_survival],
            "velocity_3628": [ev.velocity_receipts, ev.receipt_matches, cells_of, receipt_build],
            "VRO_242": [official_reading, registered_o, load_parents]}


def rule_constants(grandfathered=()):
    """The module values the rules read besides their functions' source (research r7 M3): the stamp, the E1 cut-off and
    built-in grandfather list, the run's --grandfathered ids, the goal and floors, the guard order, the E1 rule and its
    tolerance, and review_evidence's RG7, HD1, legato, silent and length rule constants."""
    # JSON-normalised (tuples become lists), so a record read back from result.json compares equal.
    return json.loads(json.dumps(_rule_constants(grandfathered)))


def _rule_constants(grandfathered):
    return dict(RULES_STAMP=RULES_STAMP, E1_SINCE=E1_SINCE, GRANDFATHERED=list(GRANDFATHERED),
                grandfathered_file_ids=sorted(set(grandfathered)), GOAL=GOAL, FLOOR=FLOOR, SHORT_LEAD=SHORT_LEAD,
                GUARD_ORDER=list(GUARD_ORDER), E1_RULE=ev.E1_RULE, E1_TOLERANCE=ev.E1_TOLERANCE,
                # research r8: review_evidence's limits too (RG7, HD1, legato, silent and length rules)
                REGISTER_RULE=ev.REGISTER_RULE, HARMONY_RULE=ev.HARMONY_RULE, LEGATO_RULE=ev.LEGATO_RULE,
                SILENT_RULE=ev.SILENT_RULE, LENGTH_RULE=ev.LENGTH_RULE)


def title_states(result):
    """FR-7 (MG-3628 T013): the five states of a title as separate records. accept.py judges only the current strict
    state and the sound question; it never writes the private pointer, a reversal or the installed state. Kept outside
    rule_table(), so the rule hashes do not change."""
    sound = (result.get("sound") or {}).get("decision")
    return dict(private="unchanged (never written here)", strict=result.get("verdict"),
                reversed="unchanged (never written here)",
                audio_qualified=sound if sound in ("pending", "not_required") else "not judged",
                installed="unchanged (never written here)")


CREDIT_LABELS = ("none", "strict", "first_pass", "grandfathered", "lead_hook_replaced", "prototype")


def write_bound(out, text, result, a):
    """MG-3652: verdict.json and binding.json (mg.binding/1) together: both to temporary names, then moved into place,
    binding last, so a binding never exists without its verdict. The check that refuses credit is C++:
    midigenesis factory binding-check."""
    c = json.loads(a.contract.read_text(encoding="utf-8"))
    folder = a.contract.resolve().parent
    final = c.get("final") or {}

    def ref(path, name):
        if path is None:
            return None
        if not Path(path).is_file():
            raise SystemExit("accept: %s %s is missing" % (name, path))
        return dict(path=str(path), sha256=sha(path))
    strict = result.get("verdict") == "strict pass"
    binding = dict(schema="mg.binding/1",
                   chart=dict(path=final["source"]["path"], sha256=sha(folder / final["source"]["path"])),
                   midi=dict(path=final["midi"]["path"], sha256=sha(folder / final["midi"]["path"])),
                   verdict=dict(sha256=ev.bytes_hash(text.encode("utf-8")), outcome=result.get("verdict")),
                   rules_stamp=result.get("rules_stamp"), rule_hashes=result.get("rule_hashes"),
                   build=dict(id=a.build_id, reader_sha256=result.get("reader_sha256")),
                   coverage=ref(a.coverage, "coverage receipt"), trace=ref(a.trace, "edit trace"),
                   credit_label=a.credit_label if strict else "none",
                   drop_sha=a.drop_sha if strict and a.credit_label == "prototype" else None,
                   written=datetime.utcnow().strftime(UTC_FORMAT))
    out.mkdir(parents=True, exist_ok=True)
    files = (("verdict.json", text), ("binding.json", ev.canonical(binding, "indent1") + "\n"))
    for name, body in files:
        with open(out / (name + ".tmp"), "w", encoding="utf-8", newline="\n") as f:
            f.write(body)
            f.flush()
            os.fsync(f.fileno())
    for name, _ in files:
        os.replace(out / (name + ".tmp"), out / name)


def rule_hashes(modes, grandfathered=()):
    """The two tool files' sha256 and, per rule (ordered by id), the sha256 of its functions' source joined by one
    newline (UTF-8), with whether it was enabled and in blocking mode, plus constants_sha256: the canonical JSON of
    rule_constants(), so a changed list, cut-off or floor changes the record. Hashing goes through review-serve."""
    rules = []
    for rid, fns in sorted(rule_table().items()):
        text = "\n".join(inspect.getsource(f) for f in fns)
        rules.append(dict(id=rid, functions=["%s.%s" % (Path(inspect.getsourcefile(f)).stem, f.__name__) for f in fns],
                          enabled=modes[rid][0], blocking_mode=modes[rid][1], code_sha256=ev.bytes_hash(text.encode("utf-8"))))
    constants = rule_constants(grandfathered)
    return dict(files={"accept.py": sha(HERE / "accept.py"), "review_evidence.py": sha(HERE / "review_evidence.py")},
                rules=rules, constants=constants,
                constants_sha256=ev.fingerprint(constants))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("contract", type=Path, nargs="?", help="mg.accept.contract/1 (omit with --batch)")
    p.add_argument("--batch", type=Path, help="MG-3641: mg.suggest.score_batch.input/1; N candidates against one O, "
                   "the scorer started once")
    p.add_argument("--guard-first", action="store_true", help="with --batch: guards first, refused candidates unscored")
    p.add_argument("--bin-dir", type=Path, default=os.environ.get("MG_BIN_DIR") or None,
                   help="folder with midigenesis.exe (default: MG_BIN_DIR)")
    p.add_argument("--keymap", type=Path, help="mg.kit.keymap/1 JSON (decision 140 silent-key rule)")
    p.add_argument("--keymap-profile", choices=sorted(KEYMAP_PROFILES), help="MG-3685: the pinned key map of a genre "
                   "profile (industrial: kit full5, resources/kit/keymaps/industrial-full5.json), instead of --keymap")
    p.add_argument("--genre", help="MG-3688: take the weights check and the kit key map from the pinned genre table "
                   "(funk, industrial); the verdict carries selection; a genre without a key map is an error verdict")
    p.add_argument("--silent-report-only", action="store_true", help="diagnostics only: report silent keys")
    p.add_argument("--receipts", type=Path, help="MG-3608 receipt folder; a proven key cell clears it")
    p.add_argument("--setup", type=Path, help="MG-3608 setup JSON for the key check")
    p.add_argument("--receipt-build", default=None, help="MG-3628 T014: the probe build (sha256) whose receipts clear "
                   "below-floor velocity cells (default: the sha256 of the studio program this run uses)")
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
    p.add_argument("--parents", type=Path, help="MG-3702: the registered parent list (parents.json: id, source_sha256, "
                   "midi_sha256); the contract's original must be the title's registered O, else an error verdict")
    p.add_argument("--grandfathered", type=Path, help="step ids (one per line, # comments) reported only under E1")
    p.add_argument("--hookmap", type=Path, help="Music's frozen hook map (hookmaps/maps/<id>.json): report hook "
                   "survival 0..1 and the 'lead/hook replaced' label (report only)")
    p.add_argument("--e1-report-only", action="store_true", help="E1 (lead interval entropy drop over 0.2 bits) as a "
                   "report only")
    p.add_argument("--require-provenance", action="store_true", help="MG-3686: refuse a parent that is not O and names "
                   "no provenance record (provenance_missing); without it only a factory-cohort parent is refused")
    p.add_argument("--historical", type=Path, help="MG-3686: the mg.provenance.historical/1 record; an O parent reports "
                   "the title's V1->V2 entry (transform often unknown)")
    p.add_argument("--target-rules", type=Path, help="MG-3715: also run `target check` (graded CHART, decision 271) on O "
                   "and the final chart with this genre rules file; a FAIL adds a cause and a strict pass becomes "
                   "retained reference (default: no check)")
    p.add_argument("--target-plan", type=Path, help="with --target-rules: the mg.target.plan/1 file")
    p.add_argument("--target-hook-check", type=Path, help="with --target-rules: the MG-3687 lock-check record")
    p.add_argument("--out", type=Path, help="MG-3652: write verdict.json and binding.json (mg.binding/1) here together")
    p.add_argument("--coverage", type=Path, help="with --out: the coverage receipt to bind")
    p.add_argument("--trace", type=Path, help="with --out: the edit trace to bind")
    p.add_argument("--build-id", default="", help="with --out: the prototype or build identity")
    p.add_argument("--credit-label", default="none", choices=CREDIT_LABELS, help="with --out: none unless a strict pass")
    p.add_argument("--drop-sha", default=None, help="with --out and --credit-label prototype: the drop sha")
    a = p.parse_args()
    if (a.contract is None) == (a.batch is None) or (a.guard_first and a.batch is None):
        p.error("give a contract, or --batch (with optional --guard-first)")
    if a.bin_dir is None:
        p.error("give --bin-dir or set MG_BIN_DIR")
    if a.keymap is not None and a.keymap_profile is not None:
        p.error("give --keymap or --keymap-profile, not both")
    if a.genre is not None and (a.keymap is not None or a.keymap_profile is not None):
        p.error("give --genre or --keymap/--keymap-profile, not both")
    if a.genre is not None:
        try:
            known = json.loads(manifest_text(GENRE_TABLE_ID))["genres"]
        except (Error, OSError, ValueError) as e:
            p.error(str(e))
        if a.genre not in known:
            p.error("unknown genre '%s' (known: %s)" % (a.genre, ", ".join(sorted(known))))
    if a.keymap_profile is not None:
        try:
            profiled = profile_keymap(a.keymap_profile)
        except (Error, OSError, ValueError) as e:
            p.error(str(e))
    os.environ.setdefault("MG_BIN_DIR", str(a.bin_dir))   # review_evidence finds mg_evidence there too
    if a.out is not None and a.batch is not None:
        p.error("--out binds one accepted result; it does not go with --batch")
    if (a.target_plan or a.target_hook_check) and a.target_rules is None:
        p.error("--target-plan and --target-hook-check go with --target-rules")
    if a.target_rules is not None and a.batch is not None:
        p.error("--target-rules checks one contract; it does not go with --batch")
    if a.out is not None and any((a.out / n).exists() for n in ("verdict.json", "binding.json")):
        p.error("--out already holds verdict.json or binding.json; nothing is replaced")
    register = dict(report_only=True) if a.register_report_only else None
    harmony = dict(report_only=a.harmony_report_only, pcset30_report_only=a.pcset30_report_only,
                   bass_line_report_only=a.bass_line_report_only)
    legato = dict(stretch_report_only=a.legato_report_only, ratio_report_only=a.held_ratio_report_only)
    km = rv = hm = sel = None
    listed = ()
    try:
        km = json.loads(a.keymap.read_text(encoding="utf-8")) if a.keymap else None
        if a.keymap_profile is not None:
            km = profiled
        if a.genre is not None:   # MG-3688: weights and dialect must be the genre's; the key map is the genre's
            sel, km = select_genre(a.genre)
            doc = json.loads((a.batch or a.contract).read_text(encoding="utf-8"))
            for key in ("weights", "dialect"):
                if doc.get(key) != sel[key]:
                    raise Error("contract %s %s differ from genre %s's %s %s" % (key, doc.get(key), a.genre, key, sel[key]))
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
        common = dict(keymap=km, silent_report_only=a.silent_report_only, receipts=a.receipts, setup=a.setup,
                      studio=a.studio, register=register, harmony=harmony, revoked=rv, legato=legato,
                      e1=dict(report_only=a.e1_report_only), grandfathered=listed, hookmap=hm,
                      receipt_build_sha=a.receipt_build, parents=load_parents(a.parents))
        if a.batch is not None:
            result = batch(a.batch, a.bin_dir, a.guard_first, edit_sizes=not a.no_edit_size, **common)
        else:
            # MG-3686: the parent's provenance is classified (and a refusal raised) before any score. It runs here,
            # outside accept() and verdict(), so the 128-142 rule code hash and Music's rule versions stay unchanged.
            hist = json.loads(a.historical.read_text(encoding="utf-8")) if a.historical else None
            prov = contract_provenance(a.contract, a.bin_dir, a.require_provenance, hist)
            result = accept(a.contract, a.bin_dir, edit_sizes=not a.no_edit_size, **common)
            result["provenance"] = prov
            if a.target_rules is not None:   # MG-3715: opt-in, outside accept() and verdict()
                tc = target_check(a.contract, a.bin_dir, a.target_rules, a.target_plan, a.target_hook_check)
                result["target_check"] = tc
                if tc["verdict"] != "PASS":
                    result.setdefault("causes", []).append("target check FAIL: CHART %s < %s (%s)" % (
                        tc["v4"]["chart"], tc["threshold"], ", ".join(tc["v4"]["reasons"]) or "below threshold"))
                    if result.get("verdict") == "strict pass":
                        result["verdict"] = "retained reference"
    except (Error, ValueError, OSError, KeyError, json.JSONDecodeError) as e:
        result = dict(schema="mg.accept.batch/1" if a.batch is not None else "mg.accept.verdict/1", verdict="error",
                      causes=[str(e)], rules_stamp=RULES_STAMP,
                      rule_hashes=rule_hashes(rule_modes(km, a.silent_report_only, rv, register, harmony, legato,
                                                         hookmap=hm or a.hookmap), listed))
    if sel is not None:
        result["selection"] = sel   # MG-3688: the versions this verdict was made with
    if a.batch is None:
        result["states"] = title_states(result)   # FR-7: five separate states (MG-3628 T013)
    print(ev.canonical(result, "indent1"))
    if a.out is not None:
        write_bound(a.out, ev.canonical(result, "indent1") + "\n", result, a)
    if a.batch is not None:
        return 3 if result.get("verdict") == "error" else 0
    return 0 if result["verdict"] == "strict pass" else 3

if __name__ == "__main__":
    sys.exit(main())
