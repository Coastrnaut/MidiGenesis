#!/usr/bin/env python3
"""Compare REAPER import reports with the independent SMF reader (MG-104 / MG-295 / MG-526; standard library only).

Each report is the JSON that scripts/daw/reaper_import_check.lua wrote after REAPER imported one MIDI file. This script
re-reads the same MIDI file with tests/oracles/smf_reader_independent.py (written from the SMF 1.0 structure, not
from the product reader) and compares, per file:

  track_count, track_names   REAPER tracks holding MIDI items vs the file's tracks that carry channel events
  note_counts, pitch_range, first_note, last_note_end, note_channels   per track (positions in quarter notes)
  first_note_sec, last_note_end_sec   the same positions in seconds (checks REAPER's imported tempo map end to end)
  programs     program changes (position, channel, program)
  controllers  CC numbers with event count and first/last value; pitch bend, channel and poly pressure counts
  tempo        tempo changes (position, BPM) and time signatures (position, meter) in REAPER's tempo map
  markers      marker meta events vs REAPER project markers (position, name)
  item_end     item end vs the track's End Of Track (informational: DAWs may trim or extend items)
  same_key_overlaps  informational: note-ons while the same key already sounds on that channel (ambiguous in MIDI)

KNOWN_FINDINGS lists the REAPER behaviours observed on SMF export version 1 files (run reaper-20261201T2020Z); they
are accepted only for version 1 runs. Version 2 (owner 2026-12-01: "Fix both, versioned") fixes both, so a version 2
run accepts no findings, and the newest run must be version 2. Every other check must always agree.

Usage:
  python -I scripts/daw/reaper_report_compare.py RUN_DIR [--write]
      RUN_DIR holds inputs/manifest.json (file name -> sha256) with the MIDI files in inputs/ and reports/<name>.json.
      Prints one line per file and check (agree / info / finding / DIFFER). --write stores comparison.json in RUN_DIR;
      without --write an existing comparison.json must match the recomputed one.
      Exit 0 when no check is DIFFER (only agreements, informational lines and KNOWN_FINDINGS), else 1.
  python -I scripts/daw/reaper_report_compare.py .autonomy/evidence/MG-104
      Checks every reaper-* run directory below (CTest governance.daw_reaper_reports).
"""
import hashlib
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests" / "oracles"))
import smf_reader_independent as smf  # noqa: E402

QN_TOL = 1e-4      # quarter notes (well under one tick at 960 PPQ)
SEC_TOL = 1e-4     # seconds
BPM_TOL = 1e-3
INFO_CHECKS = {"item_end", "same_key_overlaps"}
# Observed REAPER behaviours recorded as compatibility findings (see the run notes); every other check must agree.
KNOWN_FINDINGS = {
    "track_names": "single-track files (stems, per-track bundle files): REAPER names the track after the first "
                   "track-name event in the file, which is the song title on the conductor track",
    "last_note_end": "same-key overlapping notes on one channel: REAPER shortens the earlier note, so the last "
                     "note-off moves; counts and starts still agree",
    "last_note_end_sec": "follows last_note_end",
}


def expected(path: Path) -> dict:
    data = smf.parse_smf(path.read_bytes())
    ppq = data["division"]
    tracks = data["tracks"]
    conductor = tracks[0] if tracks else []
    tempos = smf.tempo_list(conductor)
    meters = smf.meter_list(conductor)
    out_tracks = []
    for idx, ev in enumerate(tracks):
        chan = [e for e in ev if e["kind"] in ("note_on", "note_off", "cc", "program", "pressure", "poly", "bend")]
        name = next((e["data"].decode("latin-1") for e in ev if e["kind"] == "meta" and e["type"] == 0x03), "")
        eot = max((e["tick"] for e in ev), default=0)
        if not chan:
            continue
        spans = smf.note_spans(ev)
        lanes = {}
        for e in ev:
            if e["kind"] == "cc":
                lane = lanes.setdefault(e["num"], {"cc": e["num"], "count": 0, "first_value": e["value"], "last_value": e["value"]})
                lane["count"] += 1
                lane["last_value"] = e["value"]
        out_tracks.append({
            "file_track": idx, "name": name, "notes": len(spans),
            "pitch_min": min((s[2] for s in spans), default=None), "pitch_max": max((s[2] for s in spans), default=None),
            "first_note_qn": min((s[0] for s in spans), default=0) / ppq if spans else None,
            "last_note_end_qn": max((s[1] for s in spans), default=0) / ppq if spans else None,
            "first_note_sec": smf.seconds_at(min(s[0] for s in spans), tempos, ppq) if spans else None,
            "last_note_end_sec": smf.seconds_at(max(s[1] for s in spans), tempos, ppq) if spans else None,
            "note_channels": sorted({e["ch"] for e in ev if e["kind"] == "note_on"}),
            "programs": [(e["tick"] / ppq, e["ch"], e["value"]) for e in ev if e["kind"] == "program"],
            "cc_lanes": [lanes[k] for k in sorted(lanes)],
            "pitch_bend": sum(1 for e in ev if e["kind"] == "bend"),
            "channel_pressure": sum(1 for e in ev if e["kind"] == "pressure"),
            "poly_aftertouch": sum(1 for e in ev if e["kind"] == "poly"),
            "eot_qn": eot / ppq,
            "overlaps": same_key_overlaps(ev),
        })
    markers = [(e["tick"] / ppq, e["data"].decode("latin-1")) for e in conductor if e["kind"] == "meta" and e["type"] == 0x06]
    return {"ppq": ppq, "format": data["format"], "file_tracks": len(tracks), "tracks": out_tracks,
            "tempos": [(t / ppq, 60e6 / us) for t, us in tempos], "meters": [(t / ppq, n, d) for t, n, d in meters],
            "markers": markers}


def same_key_overlaps(ev):
    """Note-ons that arrive while the same key is already sounding on the same channel (ambiguous in MIDI)."""
    active, n = {}, 0
    for e in ev:
        k = (e.get("ch"), e.get("key"))
        if e["kind"] == "note_on":
            n += 1 if active.get(k, 0) else 0
            active[k] = active.get(k, 0) + 1
        elif e["kind"] == "note_off" and active.get(k, 0):
            active[k] -= 1
    return n


def close(a, b, tol):
    if a is None or b is None:
        return a is None and b is None
    return abs(a - b) <= tol


def tempo_at(qn, tempos):
    bpm = 120.0
    for q, b in tempos:
        if q <= qn + QN_TOL:
            bpm = b
    return bpm


def compare(exp: dict, rep: dict) -> dict:
    checks = {}
    midi_tracks = [t for t in rep["tracks"] if any(i.get("is_midi") for i in t["items"])]
    empty_tracks = [t["name"] for t in rep["tracks"] if not t["items"]]
    for k in ("track_count", "track_names", "note_counts", "pitch_range", "first_note", "last_note_end", "note_channels",
              "first_note_sec", "last_note_end_sec", "programs", "controllers", "item_end", "same_key_overlaps"):
        checks[k] = []
    if len(midi_tracks) != len(exp["tracks"]):
        checks["track_count"].append(f"REAPER has {len(midi_tracks)} MIDI tracks, file has {len(exp['tracks'])} tracks with channel events")
    if empty_tracks:
        checks["track_count"].append(f"empty REAPER tracks: {empty_tracks}")
    names_r = [t["name"] for t in midi_tracks]
    names_e = [t["name"] for t in exp["tracks"]]
    if names_r != names_e:
        checks["track_names"].append(f"track names REAPER {names_r} vs file {names_e}")
    for e, r in zip(exp["tracks"], midi_tracks):
        items = [i for i in r["items"] if i.get("is_midi")]
        tag = e["name"] or f"track {e['file_track']}"
        if e["overlaps"]:
            checks["same_key_overlaps"].append(f"{tag}: {e['overlaps']} same-key overlapping note pairs in the file")
        if len(items) != 1:
            checks["track_count"].append(f"{tag}: {len(items)} MIDI items (expected 1)")
        m = {"notes": 0, "pitch_min": None, "pitch_max": None, "first_note_qn": None, "last_note_end_qn": None,
             "first_note_sec": None, "last_note_end_sec": None, "note_channels": set(), "programs": [], "cc": {},
             "other": {}}
        for it in items:
            mi = it["midi"]
            m["notes"] += mi["notes"]
            for k, f in (("pitch_min", min), ("first_note_qn", min), ("first_note_sec", min)):
                if mi.get(k) is not None:
                    m[k] = mi[k] if m[k] is None else f(m[k], mi[k])
            for k in ("pitch_max", "last_note_end_qn", "last_note_end_sec"):
                if mi.get(k) is not None:
                    m[k] = mi[k] if m[k] is None else max(m[k], mi[k])
            m["note_channels"] |= set(mi.get("note_channels", []))
            m["programs"] += [(p["qn"], p["channel"], p["program"]) for p in mi.get("program_changes", [])]
            for lane in mi.get("cc_lanes", []):
                m["cc"][lane["cc"]] = lane
            for k, v in mi.get("other_channel_events", {}).items():
                m["other"][k] = m["other"].get(k, 0) + v["count"]
        if m["notes"] != e["notes"]:
            checks["note_counts"].append(f"{tag}: notes REAPER {m['notes']} vs file {e['notes']}")
        if (m["pitch_min"], m["pitch_max"]) != (e["pitch_min"], e["pitch_max"]):
            checks["pitch_range"].append(f"{tag}: pitch range REAPER {m['pitch_min']}..{m['pitch_max']} vs file {e['pitch_min']}..{e['pitch_max']}")
        for k, ck in (("first_note_qn", "first_note"), ("last_note_end_qn", "last_note_end")):
            if not close(m[k], e[k], QN_TOL):
                checks[ck].append(f"{tag}: {k} REAPER {m[k]} vs file {e[k]}")
        if sorted(m["note_channels"]) != e["note_channels"]:
            checks["note_channels"].append(f"{tag}: note channels REAPER {sorted(m['note_channels'])} vs file {e['note_channels']}")
        for k in ("first_note_sec", "last_note_end_sec"):
            if not close(m[k], e[k], SEC_TOL):
                checks[k].append(f"{tag}: {k} REAPER {m[k]} vs file {e[k]}")
        pr = sorted(m["programs"])
        pe = sorted(e["programs"])
        if len(pr) != len(pe) or any(abs(a[0] - b[0]) > QN_TOL or a[1:] != b[1:] for a, b in zip(pr, pe)):
            checks["programs"].append(f"{tag}: programs REAPER {pr} vs file {pe}")
        ce = {l["cc"]: l for l in e["cc_lanes"]}
        if sorted(m["cc"]) != sorted(ce):
            checks["controllers"].append(f"{tag}: CC numbers REAPER {sorted(m['cc'])} vs file {sorted(ce)}")
        for num in sorted(set(m["cc"]) & set(ce)):
            a, b = m["cc"][num], ce[num]
            if (a["count"], a["first_value"], a["last_value"]) != (b["count"], b["first_value"], b["last_value"]):
                checks["controllers"].append(f"{tag}: CC{num} REAPER count/first/last {a['count']}/{a['first_value']}/{a['last_value']} "
                            f"vs file {b['count']}/{b['first_value']}/{b['last_value']}")
        for k in ("pitch_bend", "channel_pressure", "poly_aftertouch"):
            if m["other"].get(k, 0) != e[k]:
                checks["controllers"].append(f"{tag}: {k} REAPER {m['other'].get(k, 0)} vs file {e[k]}")
        item_end = max(i["end_qn"] for i in items) if items else None
        if not close(item_end, e["eot_qn"], QN_TOL):
            checks["item_end"].append(f"{tag}: item ends at {item_end} QN, End Of Track at {e['eot_qn']} QN")
    tm_d = []
    markers = rep["tempo_timesig_markers"]
    for qn, bpm in exp["tempos"]:
        hit = [mk for mk in markers if abs(mk["qn"] - qn) <= QN_TOL]
        if not hit and not (qn == 0 and abs(bpm - 120.0) <= BPM_TOL):
            tm_d.append(f"tempo {bpm:.6f} BPM at {qn} QN missing from REAPER")
    for mk in markers:
        if abs(mk["bpm"] - tempo_at(mk["qn"], exp["tempos"])) > BPM_TOL:
            tm_d.append(f"REAPER marker at {mk['qn']} QN has {mk['bpm']} BPM, file has {tempo_at(mk['qn'], exp['tempos']):.6f}")
    for qn, num, den in exp["meters"]:
        hit = [mk for mk in markers if abs(mk["qn"] - qn) <= QN_TOL and mk["timesig_num"] > 0]
        if hit:
            if (hit[0]["timesig_num"], hit[0]["timesig_den"]) != (num, den):
                tm_d.append(f"meter at {qn} QN REAPER {hit[0]['timesig_num']}/{hit[0]['timesig_den']} vs file {num}/{den}")
        elif not (qn == 0 and (num, den) == (4, 4)):
            tm_d.append(f"meter {num}/{den} at {qn} QN missing from REAPER")
    extra = [mk for mk in markers if mk["timesig_num"] > 0 and not any(abs(mk["qn"] - q) <= QN_TOL for q, _, _ in exp["meters"])]
    for mk in extra:
        tm_d.append(f"REAPER time signature {mk['timesig_num']}/{mk['timesig_den']} at {mk['qn']} QN not in the file")
    checks["tempo"] = tm_d
    mk_d = []
    pm = sorted((m["qn"], m["name"]) for m in rep["project_markers"] if not m["region"])
    em = sorted(exp["markers"])
    if len(pm) != len(em) or any(abs(a[0] - b[0]) > QN_TOL or a[1] != b[1] for a, b in zip(pm, em)):
        mk_d.append(f"markers REAPER {pm} vs file {em}")
    checks["markers"] = mk_d
    return {k: {"agree": not v, "differences": v} for k, v in checks.items()}


def run(run_dir: Path, write: bool) -> int:
    manifest = json.loads((run_dir / "inputs" / "manifest.json").read_text(encoding="utf-8"))
    # SMF export version of the imported files (manifests from before version 2 carry no field: version 1).
    version = int(manifest.get("smf_export_version", 1))
    result, bad, known = {"files": {}, "smf_export_version": version}, 0, 0
    for name, sha in sorted(manifest["files"].items()):
        mid = run_dir / "inputs" / name
        if hashlib.sha256(mid.read_bytes()).hexdigest() != sha:
            print(f"{name}: input sha256 differs from manifest")
            bad += 1
            continue
        rp = run_dir / "reports" / (Path(name).stem + ".json")
        if not rp.is_file():
            print(f"{name}: no REAPER report")
            bad += 1
            continue
        rep = json.loads(rp.read_text(encoding="utf-8"))
        exp = expected(mid)
        cmp_ = compare(exp, rep)
        overlaps = not cmp_["same_key_overlaps"]["agree"]
        summary = {"reaper_tracks": rep["track_count"], "file_tracks": exp["file_tracks"],
                   "notes": sum(t["notes"] for t in exp["tracks"]), "checks": cmp_}
        result["files"][name] = summary
        for k, v in cmp_.items():
            if v["agree"]:
                state = "agree"
            elif k in INFO_CHECKS:
                state = "info"
            elif version == 1 and k in KNOWN_FINDINGS and (k == "track_names" or overlaps):
                state = "finding"
                known += 1
            else:
                state = "DIFFER"
                bad += 1
            v["state"] = state
            print(f"{name}: {k} {state}" + ("" if v["agree"] else " - " + "; ".join(v["differences"])))
    result["known_findings"] = KNOWN_FINDINGS
    text = json.dumps(result, indent=2, sort_keys=True) + "\n"
    rec = run_dir / "comparison.json"
    if write:
        rec.write_text(text, encoding="utf-8")
    elif rec.is_file() and rec.read_text(encoding="utf-8") != text:
        print("comparison.json differs from the recomputed comparison")
        return 1
    print(f"reaper reports: files={len(result['files'])} smf_export_version={version} "
          f"unexplained_disagreements={bad} recorded_findings={known}")
    return 0 if bad == 0 else 1


def latest_version(run_dir: Path) -> int:
    return int(json.loads((run_dir / "inputs" / "manifest.json").read_text(encoding="utf-8")).get("smf_export_version", 1))

def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    root = Path(argv[1])
    if (root / "inputs" / "manifest.json").is_file():
        return run(root, "--write" in argv[2:])
    runs = sorted(p for p in root.glob("reaper-*") if (p / "inputs" / "manifest.json").is_file())
    if not runs:
        print(f"no REAPER run directories under {root}")
        return 1
    rc = 0
    for r in runs:
        print(f"== {r.name}")
        rc |= run(r, False)
    # The newest run must be of the current export version (2), where the version 1 findings are fixed: there the
    # known findings are not accepted, so any track-name or overlap difference fails as DIFFER.
    if latest_version(runs[-1]) < 2:
        print(f"newest run {runs[-1].name} imports SMF export version {latest_version(runs[-1])}; version 2 required")
        rc = 1
    print("daw_reaper_reports: OK" if rc == 0 else "daw_reaper_reports: FAILED")
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv))
