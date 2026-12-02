#!/usr/bin/env python3
"""Compare Ableton Live import reports with the independent SMF reader (MG-295 / MG-104 / MG-526; stdlib only).

Each report is the JSON that scripts/daw/ableton/MidiGenesisCheck (a Live MIDI Remote Script) wrote after Live loaded
one MIDI file through its browser, per mode ("session": into a clip slot; "arrangement": into the Arrangement).
This script re-reads the same file with tests/oracles/smf_reader_independent.py and compares per file and mode:

  track_count   Live tracks holding a MIDI clip vs the file's tracks with notes
  track_names   Live track names vs the file's track names (informational: Live names tracks after the clip/file)
  note_counts   notes per track
  notes         every note: pitch, start and duration in quarter notes (clip time), velocity; muted notes
  tempo, meter  song tempo and signature after the load vs the file's first tempo and meter (informational unless
                Live changed them: the Live Object Model exposes no tempo map, so later changes are unreadable)
  programs, controllers  not readable through the LOM: always reported as "unreadable", never as agreement

LIVE_BEHAVIOURS lists observed Live behaviour by design (not export defects); every other check must agree.

Usage:
  python -I scripts/daw/ableton_report_compare.py RUN_DIR [--write]
      RUN_DIR holds inputs.json ({"inputs_dir": <path relative to RUN_DIR>}) naming a folder with manifest.json and
      the MIDI files, and reports/<name>.json. --write stores comparison.json; without it an existing comparison.json
      must match. Exit 0 when no check is DIFFER.
  python -I scripts/daw/ableton_report_compare.py .autonomy/evidence/MG-295
      Checks every ableton-* run directory below that has reports (CTest governance.daw_ableton_reports). A run
      without reports is reported as pending and does not fail.
"""
import hashlib
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests" / "oracles"))
import smf_reader_independent as smf  # noqa: E402

QN_TOL = 1e-4
BPM_TOL = 1e-3
INFO_CHECKS = {"track_names", "tempo", "meter"}
UNREADABLE = {"programs": "program changes are not exposed by the Live Object Model",
              "controllers": "MIDI CC / pitch bend / pressure clip envelopes are not exposed by the Live Object Model",
              "tempo_map": "the Live Object Model exposes only the current song tempo and signature, no tempo map"}
LIVE_BEHAVIOURS = {}


def expected(path: Path) -> dict:
    data = smf.parse_smf(path.read_bytes())
    ppq = data["division"]
    tracks = data["tracks"]
    conductor = tracks[0] if tracks else []
    out = []
    for idx, ev in enumerate(tracks):
        spans = smf.note_spans(ev)
        if not spans:
            continue
        name = next((e["data"].decode("latin-1") for e in ev if e["kind"] == "meta" and e["type"] == 0x03), "")
        notes = sorted([s[2], round(s[0] / ppq, 6), round((s[1] - s[0]) / ppq, 6), s[3]] for s in spans)
        out.append({"file_track": idx, "name": name, "notes": notes})
    tempos = smf.tempo_list(conductor)
    meters = smf.meter_list(conductor)
    return {"tracks": out, "tempo0": 60e6 / tempos[0][1] if tempos[0][0] == 0 else 120.0,
            "tempo_changes": len(tempos), "meter0": list(meters[0][1:]) if meters[0][0] == 0 else [4, 4],
            "meter_changes": len(meters)}


def live_notes(clip):
    """Clip notes as [pitch, start_qn, dur_qn, velocity] in file time (clip time minus nothing: Live keeps the origin)."""
    return sorted([n[0], round(n[1], 6), round(n[2], 6), int(round(n[3]))] for n in clip.get("notes", []))


def compare_mode(exp: dict, rec: dict) -> dict:
    checks = {k: [] for k in ("load", "track_count", "track_names", "note_counts", "notes", "muted", "tempo", "meter")}
    if rec.get("error"):
        checks["load"].append(rec["error"])
    ltracks = [t for t in rec.get("tracks", []) if any(c.get("is_midi_clip") for c in t["clips"])]
    if len(ltracks) != len(exp["tracks"]):
        checks["track_count"].append(f"Live has {len(ltracks)} tracks with MIDI clips, file has {len(exp['tracks'])} "
                                     "tracks with notes")
    names_l = [t["name"] for t in ltracks]
    names_e = [t["name"] for t in exp["tracks"]]
    if names_l != names_e:
        checks["track_names"].append(f"Live {names_l} vs file {names_e}")
    for e, t in zip(exp["tracks"], ltracks):
        tag = e["name"] or f"track {e['file_track']}"
        clips = [c for c in t["clips"] if c.get("is_midi_clip")]
        if len(clips) != 1:
            checks["track_count"].append(f"{tag}: {len(clips)} MIDI clips (expected 1)")
        got = sorted(n for c in clips for n in live_notes(c))
        muted = sum(1 for c in clips for n in c.get("notes", []) if n[4])
        if muted:
            checks["muted"].append(f"{tag}: {muted} muted notes")
        if len(got) != len(e["notes"]):
            checks["note_counts"].append(f"{tag}: notes Live {len(got)} vs file {len(e['notes'])}")
        bad = []
        for a, b in zip(got, e["notes"]):
            if a[0] != b[0] or a[3] != b[3] or abs(a[1] - b[1]) > QN_TOL or abs(a[2] - b[2]) > QN_TOL:
                bad.append((a, b))
        if bad:
            checks["notes"].append(f"{tag}: {len(bad)} notes differ, first Live {bad[0][0]} vs file {bad[0][1]}")
    after = rec.get("after", {})
    before = rec.get("before", {})
    if after.get("tempo") is not None and abs(after["tempo"] - exp["tempo0"]) > BPM_TOL:
        checks["tempo"].append(f"song tempo after load {after['tempo']} (before {before.get('tempo')}) vs file's "
                               f"first tempo {exp['tempo0']:.6f} ({exp['tempo_changes']} tempo events)")
    if after.get("signature") and list(after["signature"]) != exp["meter0"]:
        checks["meter"].append(f"song signature after load {after['signature']} vs file's first meter {exp['meter0']} "
                               f"({exp['meter_changes']} meter events)")
    return {k: {"agree": not v, "differences": v} for k, v in checks.items()}


def run(run_dir: Path, write: bool):
    ref = json.loads((run_dir / "inputs.json").read_text(encoding="utf-8"))
    inputs = (run_dir / ref["inputs_dir"]).resolve()
    manifest = json.loads((inputs / "manifest.json").read_text(encoding="utf-8"))
    reports = run_dir / "reports"
    if not reports.is_dir() or not any(reports.glob("*.json")):
        print(f"{run_dir.name}: no Live reports (run pending)")
        return 0, "pending"
    result, bad, seen = {"files": {}, "unreadable": UNREADABLE, "live_behaviours": LIVE_BEHAVIOURS}, 0, 0
    for name, sha in sorted(manifest["files"].items()):
        if not name.endswith(".mid"):
            continue
        mid = inputs / name
        if hashlib.sha256(mid.read_bytes()).hexdigest() != sha:
            print(f"{name}: input sha256 differs from manifest")
            bad += 1
            continue
        rp = reports / (Path(name).stem + ".json")
        if not rp.is_file():
            print(f"{name}: no Live report")
            bad += 1
            continue
        seen += 1
        rep = json.loads(rp.read_text(encoding="utf-8"))
        exp = expected(mid)
        fres = {"file_tracks_with_notes": len(exp["tracks"]), "notes": sum(len(t["notes"]) for t in exp["tracks"]),
                "modes": {}}
        for mode, rec in sorted(rep.get("modes", {}).items()):
            cmp_ = compare_mode(exp, rec)
            for k, v in cmp_.items():
                if v["agree"]:
                    state = "agree"
                elif k in INFO_CHECKS:
                    state = "info"
                elif k in LIVE_BEHAVIOURS:
                    state = "live-behaviour"
                else:
                    state = "DIFFER"
                    bad += 1
                v["state"] = state
                print(f"{name} [{mode}]: {k} {state}" + ("" if v["agree"] else " - " + "; ".join(v["differences"])))
            fres["modes"][mode] = cmp_
        result["files"][name] = fres
    text = json.dumps(result, indent=2, sort_keys=True) + "\n"
    rec = run_dir / "comparison.json"
    if write:
        rec.write_text(text, encoding="utf-8")
    elif rec.is_file() and rec.read_text(encoding="utf-8") != text:
        print("comparison.json differs from the recomputed comparison")
        return 1, "stale"
    elif not rec.is_file():
        print("comparison.json missing")
        return 1, "missing"
    print(f"ableton reports: files={seen} unexplained_disagreements={bad}")
    return (0 if bad == 0 else 1), "checked"


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    root = Path(argv[1])
    if (root / "inputs.json").is_file():
        return run(root, "--write" in argv[2:])[0]
    runs = sorted(p for p in root.glob("ableton-*") if (p / "inputs.json").is_file())
    if not runs:
        print(f"no Ableton run directories under {root}")
        return 1
    rc = 0
    for r in runs:
        print(f"== {r.name}")
        rc |= run(r, False)[0]
    print("daw_ableton_reports: OK" if rc == 0 else "daw_ableton_reports: FAILED")
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv))
