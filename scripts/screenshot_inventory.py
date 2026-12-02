#!/usr/bin/env python3
"""MG-302 / MG-431: native on-screen screenshot inventory (capture, manifest build and display-free check).

Usage:
  python -I scripts/screenshot_inventory.py capture --tool PATH --raw DIR [--timeout 900]
      Runs tests/tools/screenshot_inventory (shows real studio windows on the desktop; start it only when the person at
      the computer agreed) under a hard timeout. Snapshots the studio's and Qt's per-user registry keys before and after
      and restores them from the export if anything changed. PNGs go to DIR (outside git).
  python -I scripts/screenshot_inventory.py build --raw DIR --evidence DIR [--budget-bytes 5000000]
      Writes DIR/manifest.json (every capture with name, size, SHA-256, window/state, theme, DPI; the cross-check against
      docs/round3/ux/inventory.json with a recorded reason for each uncaptured item) and copies the PNGs that fit the
      budget (all when they fit, else a representative set).
  python -I scripts/screenshot_inventory.py check [--manifest PATH]
      CTest governance.screenshot_inventory: completeness against inventory.json, hashes and sizes of committed PNGs,
      budget, labels, no absolute or user-profile paths, README statements. Needs no display. Never touches the network.
"""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INVENTORY = ROOT / "docs" / "round3" / "ux" / "inventory.json"
EVIDENCE_PARENT = ROOT / ".autonomy" / "evidence" / "MG-302"
BUDGET = 5_000_000
REG_KEYS = [r"HKCU\Software\MidiGenesis", r"HKCU\Software\MidiGenesis screenshot inventory", r"HKCU\Software\QtProject"]
PATH_LEAK = re.compile(r"(?<![A-Za-z])[A-Za-z]:[\\/]|\\Users\\|/Users/|AppData", re.IGNORECASE)

# Recorded reasons for inventoried dialogs a single unattended capture run cannot reach (no data is chosen, nothing is
# accepted). Keyed by inventory id; applied only when the capture did not produce the dialog.
REASONS = {
    "dialog:QMessageBox:Recover": "startup-only prompt shown when a recovery journal from an interrupted session exists; the run starts clean",
    "dialog:QMessageBox:Unsaved changes": "shown on close with unsaved edits; the run closes with the discard decider so nothing is kept",
    "dialog:QMessageBox": "untitled confirmation boxes (export replace, track removal) need an existing export folder or a track selected for removal; not created to avoid changing data",
    "dialog:QFileDialog:New song workspace folder": "second picker of Import archive / Restore backup, reached only after a real archive or backup folder is chosen in the first picker (rejected here)",
    "dialog:QFileDialog:Export into": "opened from inside the export assistant after choosing an export; the assistant itself is captured",
    "dialog:QFileDialog:Export song": "opened by the classic export path after a song exists; the run has no song",
    "dialog:QFileDialog:Folder for the new song": "opened from the quick start wizard's folder button; the wizard is not shown on a clean start in this run",
    "dialog:QFileDialog:Save alternative as new song": "arrangement template panel action that needs a song with sections; the panel is not hosted in a window on main",
    "dialog:QInputDialog:Generate with extension": "needs an installed extension generator; the run uses an empty temporary extension folder",
    "dialog:QInputDialog:Promote candidate": "needs at least one assistant candidate revision in the song workspace",
    "dialog:QInputDialog:Restore version": "needs more than one version in the song workspace; the run's workspace is new",
    "dialog:QInputDialog:Switch branch": "needs a second branch in the song workspace; the run's workspace has only main",
    "dialog:QMessageBox:Cancel run": "session controls confirmation; needs a running composer session",
    "dialog:QMessageBox:Promote draft": "session controls confirmation; needs an autonomous or collaborative session with a draft",
    "dialog:QMessageBox:Delete composition": "library panel confirmation; needs a saved composition in the library",
    "dialog:QMessageBox:Delete this request?": "prompt history confirmation; needs a saved request",
    "dialog:QMessageBox:Delete transcripts": "transcript controls confirmation; needs stored transcripts",
    "dialog:QMessageBox:Import portable archive": "shown after a real archive is chosen in the first picker (rejected here)",
    "dialog:QMessageBox:Promote candidate": "needs an assistant candidate revision",
    "dialog:QMessageBox:Remove candidates": "storage dialog confirmation; needs removable candidates",
    "dialog:QMessageBox:Replace the brief?": "template panel confirmation; needs a non-empty brief",
    "dialog:QMessageBox:Reset choices": "preference feedback panel confirmation; the panel is not hosted in a window on main",
    "dialog:QMessageBox:Restore backup": "shown after a real backup folder is chosen in the first picker (rejected here)",
    "dialog:QMessageBox:Restore version": "needs more than one version in the song workspace",
    "dialog:QMessageBox:Send again": "revision request panel confirmation; the panel is not hosted in a window on main",
    "dialog:QMessageBox:Start a new composer session": "composer session confirmation; needs an existing session",
    "dialog:QFileDialog:Export evaluation": "the evaluation export buttons are disabled until a song is evaluated; the run has no song",
    "dialog:QFileDialog:Export preview as MIDI": "generator export is disabled until a preview exists; the run makes no preview",
    "dialog:QFileDialog:Export portable archive": "needs an open song workspace in the classic shell; the classic run is unattached (Studio 2.0 run shows its own result)",
    "dialog:HistorySearchDialog": "needs an attached song workspace with history",
    "dialog:MergeDialog": "needs a second branch to merge from",
    "dialog:StorageDialog": "needs an attached song workspace",
    "dialog:TranscriptControlsDialog": "Tools > Transcripts was triggered in both shells; the transcript store was not connected in this run (status message: no workspace project is open), so the dialog did not open",
}

# Visualization and candidate panels that exist on main but are not hosted in any studio window (no window state).
UNHOSTED_PANELS = [
    "RoleCatalogPanel", "RoleTaskCardsPanel", "ProgressMapPanel", "TaskEventStrip", "ProvenanceBadgeLabel",
    "CompareMetricsPanel", "CandidateAnnotationPanel", "PreferenceFeedbackPanel", "RevisionRequestPanel",
    "VariantRankingPanel", "CandidateBrowserPanel", "CandidateDiffPanel", "SideBySideRollPanel", "TimelineComparePanel",
    "AgentOverlayPanel", "AgentFindingsPanel", "AgentHandoffPanel", "StageHistoryPanel", "TaskConflictPanel",
    "ResultSummaryPanel", "ArrangementTemplatePanel", "RegionLockPanel", "AbAuditionPanel",
]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 16), b""):
            h.update(chunk)
    return h.hexdigest()


def reg_query(key):
    r = subprocess.run(["reg", "query", key, "/s"], capture_output=True, text=True, errors="replace")
    return r.stdout if r.returncode == 0 else None


def cmd_capture(a):
    raw = Path(a.raw).resolve()
    raw.mkdir(parents=True, exist_ok=True)
    backup = raw / "registry-backup"
    backup.mkdir(exist_ok=True)
    before = {}
    for i, key in enumerate(REG_KEYS):
        before[key] = reg_query(key)
        if before[key] is not None:
            subprocess.run(["reg", "export", key, str(backup / f"key{i}.reg"), "/y"], capture_output=True)
    env = dict(**__import__("os").environ)
    env.pop("QT_QPA_PLATFORM", None)  # the real windows platform
    # Neutral folders without personal names: temporary files (QTemporaryDir) and the start folder of file pickers.
    scratch = ROOT / "build" / "screenshot-scratch"
    shutil.rmtree(scratch, ignore_errors=True)
    (scratch / "tmp").mkdir(parents=True)
    (scratch / "pick").mkdir()
    env["TMP"] = env["TEMP"] = str(scratch / "tmp")
    cmd = [str(Path(a.tool).resolve()), "--out", str(raw), "--timeout-s", str(max(60, a.timeout - 60)),
           "--neutral-dir", str(scratch / "pick")]
    if a.models_dir:
        cmd += ["--models-dir", str(Path(a.models_dir).resolve())]
    try:
        r = subprocess.run(cmd, env=env, timeout=a.timeout, capture_output=True, text=True, errors="replace")
        code, out = r.returncode, (r.stdout + r.stderr)
    except subprocess.TimeoutExpired as e:
        code, out = "timeout", str(e)
    restored = []
    for i, key in enumerate(REG_KEYS):
        after = reg_query(key)
        if after == before[key]:
            continue
        if before[key] is None:
            subprocess.run(["reg", "delete", key, "/f"], capture_output=True)
        else:
            subprocess.run(["reg", "delete", key, "/f"], capture_output=True)
            subprocess.run(["reg", "import", str(backup / f"key{i}.reg")], capture_output=True)
        restored.append(key)
    (raw / "capture-run.json").write_text(json.dumps({"exit": code, "registry_changed_and_restored": restored,
                                                      "output": out.strip().splitlines()[-20:]}, indent=2), encoding="utf-8")
    print(f"capture exit={code} registry_restored={restored}")
    print(out.strip()[-2000:])
    return 0 if code == 0 else 1


def coverage(capture, inv):
    captured_ids = {s["inventory_id"] for s in capture["shots"] if s.get("inventory_id")}
    rows = []
    for d in inv["docks"]:
        cid = d["id"]
        files = sorted(s["file"] for s in capture["shots"] if s.get("inventory_id") == cid)
        rows.append({"id": cid, "kind": "dock", "captured": bool(files), "files": files,
                     "reason": None if files else "dock not found in the classic run"})
    for d in inv["dialogs"]:
        cid = d["id"]
        files = sorted(s["file"] for s in capture["shots"] if s.get("inventory_id") == cid)
        reason = None
        if not files:
            reason = REASONS.get(cid, "no entry point reachable without choosing data or accepting a prompt")
        rows.append({"id": cid, "kind": "dialog", "captured": bool(files), "files": files, "reason": reason})
    extra = sorted(i for i in captured_ids if i not in {r["id"] for r in rows})
    return rows, extra


def cmd_build(a):
    raw = Path(a.raw).resolve()
    ev = Path(a.evidence).resolve()
    capture = json.loads((raw / "capture.json").read_text(encoding="utf-8"))
    run = json.loads((raw / "capture-run.json").read_text(encoding="utf-8")) if (raw / "capture-run.json").exists() else {}
    inv = json.loads(INVENTORY.read_text(encoding="utf-8"))
    shots = capture["shots"]
    for s in shots:  # re-hash from disk (the tool's hash must match)
        p = raw / s["file"]
        if sha256(p) != s["sha256"] or p.stat().st_size != int(s["bytes"]):
            sys.exit(f"hash/size mismatch for {s['file']}")
    total = sum(int(s["bytes"]) for s in shots)
    shots_ok = [s for s in shots if not s.get("blank")]
    if sum(int(s["bytes"]) for s in shots_ok) <= a.budget_bytes:
        commit = {s["file"] for s in shots_ok}
    else:  # representative set: one window per shell and theme, the edit page, compose page, and the first dialogs
        commit, used = set(), 0
        def take(s):
            nonlocal used
            if s["file"] not in commit and used + int(s["bytes"]) <= a.budget_bytes:
                commit.add(s["file"]); used += int(s["bytes"])
        prio = [s for s in shots if s["kind"] == "window" and (s["shell"] == "classic" or ("edit" in s["subject"] or "compose" in s["subject"]))]
        prio += [s for s in shots if s["kind"] == "dialog"]
        prio += [s for s in shots if s["kind"] == "dock" and s["shell"] == "classic"]
        for s in sorted((s for s in prio if not s.get("blank")), key=lambda s: int(s["bytes"])):
            take(s)
    ev.mkdir(parents=True, exist_ok=True)
    for f in ev.glob("*.png"):
        f.unlink()
    for s in shots:
        s["committed"] = s["file"] in commit
        if s["committed"]:
            shutil.copy2(raw / s["file"], ev / s["file"])
    rows, extra = coverage(capture, inv)
    manifest = {
        "schema_version": 1,
        "feature": "MG-302",
        "related": ["MG-431"],
        "label": "actual native on-screen captures",
        "generator": capture["generator"] + " + scripts/screenshot_inventory.py",
        "captured_at_utc": capture["captured_at_utc"],
        "platform": capture["platform"],
        "qt_version": capture["qt_version"],
        "style": capture["style"],
        "system_color_scheme": capture["system_color_scheme"],
        "remote_session": capture["remote_session"],
        "screen": capture.get("screen"),
        "screens": capture.get("screens"),
        "renderer": capture["renderer"],
        "isolation": "temporary INI settings for every QSettings, temporary journal/library/extensions/song workspace, empty in-memory credential store, no audio device, mock MIDI ports, no network object, no provider call; no mouse or keyboard input",
        "registry_changed_and_restored": run.get("registry_changed_and_restored", []),
        "capture_exit": run.get("exit"),
        "human_visual_review": "owner-pending (MG-431)",
        "storage": {"committed_png_budget_bytes": a.budget_bytes, "all_png_bytes": total,
                    "committed_png_bytes": sum(int(s["bytes"]) for s in shots if s["committed"]),
                    "uncommitted": "kept outside git on the capturing computer; identified here by SHA-256"},
        "counts": {
            "shots": len(shots),
            "blank": sum(1 for s in shots if s.get("blank")),
            "committed": sum(1 for s in shots if s["committed"]),
            "inventory_items": len(rows),
            "inventory_captured": sum(1 for r in rows if r["captured"]),
            "inventory_missing_with_reason": sum(1 for r in rows if not r["captured"]),
        },
        "shots": shots,
        "inventory_coverage": rows,
        "captured_outside_inventory": extra,
        "unhosted_panels": [{"panel": p, "reason": "exists on main but no studio window hosts it (no window state to capture); covered by its own offscreen GUI test"} for p in UNHOSTED_PANELS],
        "run_notes": capture.get("notes", []),
        "errors": capture.get("errors", []),
    }
    text = json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"
    (ev / "manifest.json").write_text(text, encoding="utf-8")
    print(f"built {ev / 'manifest.json'}: shots={len(shots)} committed={manifest['counts']['committed']} "
          f"inventory={manifest['counts']['inventory_captured']}/{len(rows)}")
    return 0


def latest_manifest():
    found = sorted(EVIDENCE_PARENT.glob("native-*/manifest.json"))
    return found[-1] if found else None


def cmd_check(a):
    errs = []
    mpath = Path(a.manifest) if a.manifest else latest_manifest()
    if not mpath or not mpath.exists():
        print("screenshot_inventory: FAIL no manifest under .autonomy/evidence/MG-302/native-*/")
        return 1
    text = mpath.read_text(encoding="utf-8")
    m = json.loads(text)
    d = mpath.parent
    inv = json.loads(INVENTORY.read_text(encoding="utf-8"))
    if PATH_LEAK.search(text):
        errs.append("manifest contains an absolute or user-profile path")
    if m.get("platform") != "windows":
        errs.append("platform is not the native windows platform")
    if m.get("human_visual_review") != "owner-pending (MG-431)":
        errs.append("human visual review must stay owner-pending (MG-431)")
    for k in ("screen", "renderer", "qt_version", "captured_at_utc"):
        if not m.get(k):
            errs.append(f"missing {k}")
    shots = m.get("shots", [])
    if not shots:
        errs.append("no shots")
    names = set()
    for s in shots:
        for k in ("file", "bytes", "sha256", "shell", "kind", "subject", "state", "theme", "method", "width", "height", "device_pixel_ratio"):
            if k not in s:
                errs.append(f"shot {s.get('file')} lacks {k}")
        if s.get("label") != "actual":
            errs.append(f"shot {s.get('file')} is not labelled actual")
        if s.get("file") in names:
            errs.append(f"duplicate shot {s.get('file')}")
        names.add(s.get("file"))
        if not re.fullmatch(r"[0-9a-f]{64}", str(s.get("sha256", ""))):
            errs.append(f"bad sha256 for {s.get('file')}")
        p = d / str(s.get("file"))
        if s.get("committed") and s.get("blank"):
            errs.append(f"blank capture committed: {s['file']}")
        if s.get("committed"):
            if not p.exists():
                errs.append(f"committed PNG missing: {s['file']}")
            elif sha256(p) != s["sha256"] or p.stat().st_size != int(s["bytes"]):
                errs.append(f"hash or size mismatch: {s['file']}")
        elif p.exists():
            errs.append(f"uncommitted PNG present: {s['file']}")
    pngs = list(d.glob("*.png"))
    if {p.name for p in pngs} - {s["file"] for s in shots if s.get("committed")}:
        errs.append("PNG files not listed as committed in the manifest")
    if sum(p.stat().st_size for p in pngs) > BUDGET:
        errs.append("committed PNGs exceed the 5 MB budget")
    # Completeness against the inventory: every dock and dialog captured or with a recorded reason.
    cov = {r["id"]: r for r in m.get("inventory_coverage", [])}
    for item in inv["docks"] + inv["dialogs"]:
        r = cov.get(item["id"])
        if r is None:
            errs.append(f"inventory item without coverage row: {item['id']}")
        elif r["captured"]:
            missing = [f for f in r["files"] if f not in names]
            if not r["files"] or missing:
                errs.append(f"{item['id']} marked captured without listed shots")
        elif not (r.get("reason") or "").strip():
            errs.append(f"{item['id']} not captured and no reason recorded")
    for rid in cov:
        if rid not in {i["id"] for i in inv["docks"] + inv["dialogs"]}:
            errs.append(f"coverage row for an id not in inventory.json: {rid}")
    # Window states: both shells, every workspace page, three themes.
    themes = {"light", "dark", "high-contrast"}
    for shell in ("classic", "studio2"):
        got = {s["theme"] for s in shots if s["shell"] == shell and s["kind"] == "window"}
        if got != themes:
            errs.append(f"{shell} window lacks themes {sorted(themes - got)}")
    for ws in ("compose", "edit", "arrange", "analyze", "history"):
        got = {s["theme"] for s in shots if s["shell"] == "studio2" and s["kind"] == "window" and s["subject"] == f"page:{ws}"}
        if got != themes:
            errs.append(f"studio2 page {ws} lacks themes {sorted(themes - got)}")
    c = m.get("counts", {})
    if c.get("shots") != len(shots) or c.get("inventory_items") != len(cov):
        errs.append("counts do not match the lists")
    readme = d / "README.md"
    if not readme.exists():
        errs.append("README.md missing")
    else:
        rt = readme.read_text(encoding="utf-8").lower()
        for phrase in ("remote desktop", "native", "owner-pending", "mg-431", "dpi"):
            if phrase not in rt:
                errs.append(f"README lacks '{phrase}'")
        if PATH_LEAK.search(readme.read_text(encoding="utf-8")):
            errs.append("README contains an absolute or user-profile path")
    if errs:
        for e in errs:
            print("ERROR", e)
        print(f"screenshot_inventory: FAIL ({len(errs)} problems)")
        return 1
    print(f"screenshot_inventory: OK shots={len(shots)} committed={sum(1 for s in shots if s.get('committed'))} "
          f"inventory={sum(1 for r in cov.values() if r['captured'])}/{len(cov)} captured, rest with reasons")
    return 0


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("capture")
    c.add_argument("--tool", required=True)
    c.add_argument("--raw", required=True)
    c.add_argument("--models-dir")
    c.add_argument("--timeout", type=int, default=900)
    b = sub.add_parser("build")
    b.add_argument("--raw", required=True)
    b.add_argument("--evidence", required=True)
    b.add_argument("--budget-bytes", type=int, default=BUDGET)
    k = sub.add_parser("check")
    k.add_argument("--manifest")
    a = ap.parse_args()
    if a.cmd == "capture" and a.timeout > 900:
        sys.exit("timeout above 15 minutes refused")
    return {"capture": cmd_capture, "build": cmd_build, "check": cmd_check}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
