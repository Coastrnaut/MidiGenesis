#!/usr/bin/env python3
"""MG-302 / MG-431 / MG-609: native on-screen screenshot inventory (capture, manifest build and display-free checks).

Usage:
  python -I scripts/screenshot_inventory.py capture --tool PATH [--program NAME] --raw DIR [--timeout 900] [--models-dir DIR]
      Runs tests/tools/screenshot_inventory (shows real studio windows on the desktop; start it only when the person at
      the computer agreed) under a hard timeout. Snapshots the studio's and Qt's per-user registry keys before and after
      and restores them from the export if anything changed. PNGs go to DIR (outside git).
  python -I scripts/screenshot_inventory.py build --raw DIR --evidence DIR [--feature MG-302|MG-609] [--budget-bytes N]
      Writes DIR/manifest.json (every capture with name, size, SHA-256, window/state, theme, DPI; the cross-check against
      docs/round3/ux/inventory.json with a recorded reason for each uncaptured item; for MG-609 also the cross-check
      against docs/round4/ux/ia-catalogue.json and the 18 Round 4 surfaces) and copies the PNGs that fit the budget (all
      when they fit, else a representative set). MG-609 also writes a README.md template when none exists.
  python -I scripts/screenshot_inventory.py check [--manifest PATH] [--feature MG-302|MG-609]
      CTest governance.screenshot_inventory: the latest MG-302 manifest and, when present, the latest MG-609 manifest
      (completeness, hashes and sizes of committed PNGs, budget, labels, no absolute or user-profile paths, README
      statements, owner review pending). No MG-609 manifest yet: reported as pending (the lead runs the capture with the
      owner's agreement). Needs no display. Never touches the network.
  python -I scripts/screenshot_inventory.py plan-run --tool PATH [--program NAME] --out DIR [--models-dir DIR]
      CTest ux.screenshot_inventory_plan: runs the tool with --dry-run --round4-only (offscreen platform forced by the
      tool before the application starts; no window, no image) and then plan-check on DIR/plan.json.
  python -I scripts/screenshot_inventory.py plan-check --plan PATH
      The dry-run plan covers the 18 Round 4 surfaces (three themes where required), every Panels group, Settings
      section, guided tour step and Review section, and every Studio 2.0 catalogue page/tab/panel/dock (planned or with
      a recorded reason); no image was written; no path leaks.
  python -I scripts/screenshot_inventory.py self-test
      CTest governance.screenshot_inventory_selftest: synthetic raw captures -> MG-609 manifest -> check passes; each
      injected defect fails.
"""
import argparse
import copy
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INVENTORY = ROOT / "docs" / "round3" / "ux" / "inventory.json"
CATALOGUE = ROOT / "docs" / "round4" / "ux" / "ia-catalogue.json"
EVIDENCE = {"MG-302": ROOT / ".autonomy" / "evidence" / "MG-302", "MG-609": ROOT / ".autonomy" / "evidence" / "MG-609"}
REVIEW = {"MG-302": "owner-pending (MG-431)", "MG-609": "owner-pending (MG-609)"}
BUDGET = 5_000_000
REG_KEYS = [r"HKCU\Software\MidiGenesis", r"HKCU\Software\MidiGenesis screenshot inventory", r"HKCU\Software\QtProject"]
PATH_LEAK = re.compile(r"(?<![A-Za-z])[A-Za-z]:[\\/]|\\Users\\|/Users/|AppData", re.IGNORECASE)
THEMES = {"light", "dark", "high-contrast"}

# The 18 Round 4 surface ids (the MG-608 gate list; tests/gui/test_round4_accessibility_gate.cpp kSurfaces).
R4_SURFACES = ["start_screen", "connect_claude", "local_offer", "connection_status", "ai_song_flow", "context_ai_actions",
               "ai_activity", "page_create", "page_edit", "page_arrange", "page_review", "panels_tab",
               "command_palette", "settings_window", "level_switch", "guided_tour", "composer_tools", "roles_cost_note"]
# Surfaces captured in all three themes (windows, pages and every Round 4 dialog); the rest light only (budget).
R4_THEMED = ["start_screen", "connect_claude", "local_offer", "connection_status", "page_create", "page_edit",
             "page_arrange", "page_review", "panels_tab", "command_palette", "settings_window", "guided_tour"]
R4_KINDS = ("page", "tab", "panel", "dock", "dialog")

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
    "dialog:RegisterPlannerDialog": "added by MG-638 after the latest native capture run; recorded at the next native re-capture",
    "dialog:TranscriptControlsDialog": "Tools > Transcripts was triggered in both shells; the transcript store was not connected in this run (status message: no workspace project is open), so the dialog did not open",
}

# MG-609: recorded reasons for Round 4 catalogue items one capture run cannot reach (keyed by catalogue id).
R4_REASONS = {
    "dialog:QuickStartWizard": "File > New song opens only in a window without an attached song workspace; every capture window opens a temporary song workspace",
    "dialog:TakeReviewDialog": "shown by Stop after a MIDI recording; the run opens mock MIDI ports and records nothing",
    "dialog:ProviderHandoffDialog": "built (MG-461) but not opened from any menu (catalogue: not reachable today)",
    "dialog:QMessageBox:Consent needed": "role settings confirmation shown only when a provider is chosen for a role without recorded consent; nothing is chosen or accepted in the run",
}

# Visualization and candidate panels that exist on main but are not hosted in any studio window (no window state).
UNHOSTED_PANELS = [
    "RoleCatalogPanel", "RoleTaskCardsPanel", "ProgressMapPanel", "TaskEventStrip", "ProvenanceBadgeLabel",
    "CompareMetricsPanel", "CandidateAnnotationPanel", "PreferenceFeedbackPanel", "RevisionRequestPanel",
    "VariantRankingPanel", "CandidateBrowserPanel", "CandidateDiffPanel", "SideBySideRollPanel", "TimelineComparePanel",
    "AgentOverlayPanel", "AgentFindingsPanel", "AgentHandoffPanel", "StageHistoryPanel", "TaskConflictPanel",
    "ResultSummaryPanel", "ArrangementTemplatePanel", "RegionLockPanel", "AbAuditionPanel",
]

README_PHRASES = {"MG-302": ("remote desktop", "native", "owner-pending", "mg-431", "dpi"),
                  "MG-609": ("remote desktop", "native", "owner-pending", "mg-609", "dpi", "mock")}


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 16), b""):
            h.update(chunk)
    return h.hexdigest()


def load_json(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))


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
    env = dict(os.environ)
    env.pop("QT_QPA_PLATFORM", None)  # the real windows platform
    # Neutral folders without personal names: temporary files (QTemporaryDir) and the start folder of file pickers.
    scratch = ROOT / "build" / "screenshot-scratch"
    shutil.rmtree(scratch, ignore_errors=True)
    (scratch / "tmp").mkdir(parents=True)
    (scratch / "pick").mkdir()
    env["TMP"] = env["TEMP"] = str(scratch / "tmp")
    cmd = [str(Path(a.tool).resolve()), *([a.program] if a.program else []), "--out", str(raw), "--timeout-s", str(max(60, a.timeout - 60)),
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


# ---- coverage ------------------------------------------------------------------------------------------------------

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


def catalogue_items(cat):
    """Studio 2.0 catalogue items that need a Round 4 coverage row (page, tab, panel, dock, dialog; not retired)."""
    out = []
    for it in cat["items"]:
        if it.get("kind") not in R4_KINDS or "studio2" not in it.get("shells", []):
            continue
        if (it.get("home") or {}).get("type") == "retire":
            continue
        out.append(it)
    return out


def shot_catalogue_ids(s):
    """Catalogue ids a shot shows: its own tags, plus the MG-302 dock-tab and page subjects mapped to catalogue ids."""
    ids = set()
    for k in ("catalogue_id", "inventory_id"):
        if s.get(k):
            ids.add(s[k])
    subj = s.get("subject", "")
    m = re.fullmatch(r"dock:([^/]+)/tab:(.+)", subj)
    if m:
        ids.add(f"tab:{m.group(1)}/{m.group(2)}")
    if s.get("kind") == "window" and subj.startswith("page:"):
        ids.add(subj)
    return ids


def r4_reason(it):
    cid = it["id"]
    if cid in R4_REASONS:
        return R4_REASONS[cid]
    if cid in REASONS:
        return REASONS[cid]
    if not it.get("reachable_today", True):
        return "catalogue: not reachable today (" + (it.get("current") or "no entry point") + ")"
    if it["kind"] == "dialog":
        return "no entry point reachable without choosing data or accepting a prompt"
    return None


def round4_coverage(shots, cat, generic=True):
    by_id = {}
    for s in shots:
        for cid in shot_catalogue_ids(s):
            by_id.setdefault(cid, []).append(s["file"])
    rows = []
    for it in catalogue_items(cat):
        files = sorted(set(by_id.get(it["id"], [])))
        reason = None
        if not files:
            reason = r4_reason(it)
            if reason is None and generic:
                reason = f"{it['kind']} not reached by the Panels tab anchors or the page captures in this run"
        rows.append({"id": it["id"], "kind": it["kind"], "captured": bool(files), "files": files, "reason": reason})
    return rows


def catalogue_summary(cat):
    out = {}
    for kind, why in (("menu", "menus are part of every window capture (menu bar); menus are not opened (no input)"),
                      ("area", "areas (header, page tabs, transport, level switch, task strip) are part of the window and page captures"),
                      ("action", "actions are commands, not screenshot subjects; their menus and dialogs are covered above")):
        n = sum(1 for it in cat["items"] if it.get("kind") == kind and "studio2" in it.get("shells", []))
        out[kind] = {"items": n, "reason": why}
    return out


def r4_surface_files(shots):
    return {sid: sorted(s["file"] for s in shots if s.get("r4_surface") == sid) for sid in R4_SURFACES}


# ---- build ---------------------------------------------------------------------------------------------------------

def representative(shots, budget, feature):
    commit, used = set(), 0

    def take(s):
        nonlocal used
        if s["file"] not in commit and used + int(s["bytes"]) <= budget:
            commit.add(s["file"])
            used += int(s["bytes"])

    if feature == "MG-609":
        tiers = [
            [s for s in shots if s["kind"] == "r4-dialog"],
            [s for s in shots if s["kind"] == "r4-page" and s["theme"] == "light"],
            [s for s in shots if s["kind"] in ("r4-indicator", "r4-menu", "r4-window", "r4-panels-group")],
            [s for s in shots if s["kind"] == "r4-panel" and not s.get("panels_group")],
            [s for s in shots if s["kind"] in ("r4-section", "r4-step")],
            [s for s in shots if s["kind"] == "r4-page"],
            [s for s in shots if s["kind"] == "r4-panel"],
            [s for s in shots if s["kind"] == "dialog"],
            [s for s in shots if s["kind"] == "window" and s["shell"] == "classic"],
            [s for s in shots if s["kind"] in ("dock", "dock-tab")],
        ]
    else:  # MG-302: one window per shell and theme, the edit page, compose page, and the first dialogs
        tiers = [[s for s in shots if s["kind"] == "window" and (s["shell"] == "classic" or ("edit" in s["subject"] or "compose" in s["subject"]))]
                 + [s for s in shots if s["kind"] == "dialog"]
                 + [s for s in shots if s["kind"] == "dock" and s["shell"] == "classic"]]
    for tier in tiers:
        for s in sorted((s for s in tier if not s.get("blank")), key=lambda s: int(s["bytes"])):
            take(s)
    return commit


README_609 = """# MG-609 native screenshots (Round 4)

Actual captures of the live studio on the native Windows platform (not offscreen), taken by
`tests/tools/screenshot_inventory` started through `scripts/screenshot_inventory.py capture` by the lead with the
owner's agreement. The run may have used Remote Desktop; the screen, DPI and `remote_session` fields of
`manifest.json` say what the capture saw.

- Round 4 pass: start screen, guided tour, Connect Claude, announced offline fallback, connection status, local model
  offer, the four Studio pages in both levels and three themes, Review sections, every Panels tab anchor, command
  palette, Settings window sections, AI activity, contextual AI actions, AI song flow, composer session and Roles role
  settings. Providers were mock only (scripted model list that refuses, scripted local detection, fake key held in
  memory); nothing was contacted.
- The MG-302 passes (classic and Studio 2.0 windows, docks and reachable dialogs) ran in the same capture.
- Every shot: name, size, SHA-256, window/state, theme and DPI in `manifest.json`; PNGs within the 5 MB budget are
  committed here, the rest are identified by hash only. Coverage against docs/round3/ux/inventory.json and
  docs/round4/ux/ia-catalogue.json gives a reason for everything not captured.
- Owner visual review: owner-pending (MG-609). No human or owner result is recorded here.
"""


def cmd_build(a):
    raw = Path(a.raw).resolve()
    ev = Path(a.evidence).resolve()
    feature = a.feature
    capture = load_json(raw / "capture.json")
    run = load_json(raw / "capture-run.json") if (raw / "capture-run.json").exists() else {}
    inv = load_json(INVENTORY)
    shots = capture["shots"]
    if capture.get("mode") == "dry-run" or any(s.get("planned") for s in shots):
        sys.exit("a dry-run plan is not a capture; refusing to build a manifest from it")
    for s in shots:  # re-hash from disk (the tool's hash must match)
        p = raw / s["file"]
        if sha256(p) != s["sha256"] or p.stat().st_size != int(s["bytes"]):
            sys.exit(f"hash/size mismatch for {s['file']}")
    total = sum(int(s["bytes"]) for s in shots)
    shots_ok = [s for s in shots if not s.get("blank")]
    if sum(int(s["bytes"]) for s in shots_ok) <= a.budget_bytes:
        commit = {s["file"] for s in shots_ok}
    else:
        commit = representative(shots, a.budget_bytes, feature)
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
        "feature": feature,
        "related": ["MG-431"] if feature == "MG-302" else ["MG-302", "MG-431", "MG-608"],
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
        "human_visual_review": REVIEW[feature],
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
    if feature == "MG-609":
        cat = load_json(CATALOGUE)
        r4rows = round4_coverage(shots, cat)
        manifest["isolation"] += ("; Round 4 pass: in-memory credential store holding a fake key, scripted mock Claude model "
                                  "list that refuses the connection, scripted mock local detection (found / no server); no socket")
        manifest["round4_surfaces"] = r4_surface_files(shots)
        manifest["round4_coverage"] = r4rows
        manifest["catalogue_summary"] = catalogue_summary(cat)
        manifest["counts"].update({
            "round4_items": len(r4rows),
            "round4_captured": sum(1 for r in r4rows if r["captured"]),
            "round4_missing_with_reason": sum(1 for r in r4rows if not r["captured"]),
            "round4_surfaces_captured": sum(1 for v in manifest["round4_surfaces"].values() if v),
        })
        if not (ev / "README.md").exists():
            (ev / "README.md").write_text(README_609, encoding="utf-8")
    text = json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"
    (ev / "manifest.json").write_text(text, encoding="utf-8")
    print(f"built {feature} manifest: shots={len(shots)} committed={manifest['counts']['committed']} "
          f"inventory={manifest['counts']['inventory_captured']}/{len(rows)}"
          + (f" round4={manifest['counts']['round4_captured']}/{manifest['counts']['round4_items']}" if feature == "MG-609" else ""))
    return 0


# ---- check ---------------------------------------------------------------------------------------------------------

def latest_manifest(feature):
    found = sorted(EVIDENCE[feature].glob("native-*/manifest.json"))
    return found[-1] if found else None


def check_manifest(mpath, feature, budget=BUDGET):
    """Returns (errors, summary line)."""
    errs = []
    mpath = Path(mpath)
    text = mpath.read_text(encoding="utf-8")
    m = json.loads(text)
    d = mpath.parent
    inv = load_json(INVENTORY)
    if PATH_LEAK.search(text):
        errs.append("manifest contains an absolute or user-profile path")
    if m.get("feature", "MG-302") != feature:
        errs.append(f"manifest feature is {m.get('feature')}, expected {feature}")
    if m.get("platform") != "windows":
        errs.append("platform is not the native windows platform")
    if m.get("human_visual_review") != REVIEW[feature]:
        errs.append(f"human visual review must stay {REVIEW[feature]}")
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
        if s.get("planned"):
            errs.append(f"shot {s.get('file')} is a dry-run plan entry, not a capture")
        if s.get("theme") not in THEMES:
            errs.append(f"shot {s.get('file')} has an unknown theme {s.get('theme')}")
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
    if sum(p.stat().st_size for p in pngs) > budget:
        errs.append(f"committed PNGs exceed the {budget} byte budget")
    # Completeness against the Round 3 inventory: every dock and dialog captured or with a recorded reason.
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
    # Window states: both shells, every workspace page, three themes (the MG-302 passes run in both capture kinds).
    for shell in ("classic", "studio2"):
        got = {s["theme"] for s in shots if s.get("shell") == shell and s.get("kind") == "window"}
        if got != THEMES:
            errs.append(f"{shell} window lacks themes {sorted(THEMES - got)}")
    for ws in ("compose", "edit", "arrange", "analyze", "history"):
        got = {s["theme"] for s in shots if s.get("shell") == "studio2" and s.get("kind") == "window" and s.get("subject") == f"page:{ws}"}
        if got != THEMES:
            errs.append(f"studio2 page {ws} lacks themes {sorted(THEMES - got)}")
    c = m.get("counts", {})
    if c.get("shots") != len(shots) or c.get("inventory_items") != len(cov):
        errs.append("counts do not match the lists")
    if feature == "MG-609":
        errs += check_round4(m, names)
    readme = d / "README.md"
    if not readme.exists():
        errs.append("README.md missing")
    else:
        rtext = readme.read_text(encoding="utf-8")
        rt = rtext.lower()
        for phrase in README_PHRASES[feature]:
            if phrase not in rt:
                errs.append(f"README lacks '{phrase}'")
        if PATH_LEAK.search(rtext):
            errs.append("README contains an absolute or user-profile path")
    summary = (f"shots={len(shots)} committed={sum(1 for s in shots if s.get('committed'))} "
               f"inventory={sum(1 for r in cov.values() if r['captured'])}/{len(cov)} captured")
    if feature == "MG-609":
        r4 = m.get("round4_coverage", [])
        summary += f" round4={sum(1 for r in r4 if r['captured'])}/{len(r4)} captured, surfaces={sum(1 for v in (m.get('round4_surfaces') or {}).values() if v)}/18"
    return errs, summary + ", rest with reasons"


def check_round4(m, names):
    errs = []
    shots = m.get("shots", [])
    cat = load_json(CATALOGUE)
    surfaces = m.get("round4_surfaces") or {}
    for sid in R4_SURFACES:
        listed = surfaces.get(sid) or []
        actual = [s["file"] for s in shots if s.get("r4_surface") == sid]
        if not actual:
            errs.append(f"Round 4 surface {sid} has no shot")
        if sorted(listed) != sorted(actual) or any(f not in names for f in listed):
            errs.append(f"round4_surfaces entry for {sid} does not match the shots")
    for sid in R4_THEMED:
        got = {s["theme"] for s in shots if s.get("r4_surface") == sid}
        if got and got != THEMES:
            errs.append(f"Round 4 surface {sid} lacks themes {sorted(THEMES - got)}")
    rows = {r["id"]: r for r in m.get("round4_coverage", [])}
    expected = {it["id"] for it in catalogue_items(cat)}
    for cid in sorted(expected):
        r = rows.get(cid)
        if r is None:
            errs.append(f"catalogue item without Round 4 coverage row: {cid}")
        elif r["captured"]:
            if not r["files"] or any(f not in names for f in r["files"]):
                errs.append(f"{cid} marked captured without listed shots")
        elif not (r.get("reason") or "").strip():
            errs.append(f"{cid} not captured and no reason recorded")
    for cid in rows:
        if cid not in expected:
            errs.append(f"Round 4 coverage row for an id not in the catalogue: {cid}")
    c = m.get("counts", {})
    if c.get("round4_items") != len(rows):
        errs.append("Round 4 counts do not match the coverage rows")
    if not isinstance(m.get("catalogue_summary"), dict):
        errs.append("catalogue_summary missing")
    return errs


def cmd_check(a):
    features = [a.feature] if a.feature else ["MG-302", "MG-609"]
    failed = False
    parts = []
    for feature in features:
        mpath = Path(a.manifest) if a.manifest else latest_manifest(feature)
        if not mpath or not mpath.exists():
            if feature == "MG-609" and not a.manifest:
                print("MG-609 capture pending (lead run with owner agreement): no manifest under .autonomy/evidence/MG-609/native-*/")
                parts.append("MG-609 pending")
                continue
            print(f"ERROR no {feature} manifest" + ("" if a.manifest else f" under .autonomy/evidence/{feature}/native-*/"))
            failed = True
            continue
        errs, summary = check_manifest(mpath, feature)
        if errs:
            for e in errs:
                print(f"ERROR {feature}: {e}")
            print(f"{feature} manifest FAIL ({len(errs)} problems)")
            failed = True
        else:
            print(f"{feature} manifest OK {summary}")
            parts.append(f"{feature} ok")
    if failed:
        print("screenshot_inventory: FAIL")
        return 1
    print("screenshot_inventory: OK (" + ", ".join(parts) + ")")
    return 0


# ---- dry-run plan --------------------------------------------------------------------------------------------------

def check_plan(plan, plan_dir=None):
    errs = []
    text = json.dumps(plan)
    if PATH_LEAK.search(text):
        errs.append("plan contains an absolute or user-profile path")
    if plan.get("mode") != "dry-run":
        errs.append("plan mode is not dry-run")
    if plan.get("platform") != "offscreen":
        errs.append("plan was not made on the offscreen platform")
    for e in plan.get("errors", []):
        errs.append(f"tool error: {e}")
    shots = plan.get("shots", [])
    if not shots:
        errs.append("plan has no planned captures")
    if any(not s.get("planned") or "sha256" in s for s in shots):
        errs.append("plan contains a capture record (a dry-run writes planned entries only)")
    if plan_dir is not None and list(Path(plan_dir).glob("*.png")):
        errs.append("the dry-run wrote an image")
    for sid in R4_SURFACES:
        if not any(s.get("r4_surface") == sid for s in shots):
            errs.append(f"Round 4 surface {sid} not planned")
    for sid in R4_THEMED:
        got = {s.get("theme") for s in shots if s.get("r4_surface") == sid}
        if got and got != THEMES:
            errs.append(f"Round 4 surface {sid} lacks themes {sorted(THEMES - got)}")
    cat = load_json(CATALOGUE)
    groups = {g["id"] for g in cat["panels_groups"]}
    got_groups = {s.get("panels_group") for s in shots if s.get("kind") == "r4-panel" and s.get("panels_group")}
    if groups - got_groups:
        errs.append(f"Panels groups not planned: {sorted(groups - got_groups)}")
    for sec in cat["settings_sections"]:
        if not any(s.get("subject") == f"settings:{sec['id']}" for s in shots):
            errs.append(f"Settings section {sec['id']} not planned")
    steps = {s.get("subject") for s in shots if s.get("r4_surface") == "guided_tour"}
    for n in range(1, 8):
        if f"guided tour step {n}" not in steps:
            errs.append(f"guided tour step {n} not planned")
    if not any(s.get("kind") == "r4-section" and str(s.get("subject", "")).startswith("review:") for s in shots):
        errs.append("no Review section planned")
    for level in ("simple", "professional"):
        if not any(s.get("kind") == "r4-page" and s.get("level") == level for s in shots):
            errs.append(f"no page planned at level {level}")
    # Catalogue: pages, tabs, panels and docks must be planned (or carry a recorded reason); dialogs come from the
    # MG-302 dialog sweep in the full capture and may fall back to their recorded reasons here.
    rows = round4_coverage(shots, cat, generic=False)
    missing = [r["id"] for r in rows if not r["captured"] and r["kind"] != "dialog" and not r["reason"]]
    for cid in missing:
        errs.append(f"catalogue item not planned and without a reason: {cid}")
    planned = sum(1 for r in rows if r["captured"])
    return errs, f"surfaces={sum(1 for sid in R4_SURFACES if any(s.get('r4_surface') == sid for s in shots))}/18 planned={len(shots)} catalogue={planned}/{len(rows)}"


def cmd_plan_check(a):
    p = Path(a.plan)
    if not p.exists():
        print(f"screenshot plan: FAIL no plan file {p.name}")
        return 1
    errs, summary = check_plan(load_json(p), p.parent)
    if errs:
        for e in errs:
            print("ERROR", e)
        print(f"screenshot plan: FAIL ({len(errs)} problems)")
        return 1
    print(f"screenshot plan: OK {summary}")
    return 0


def cmd_plan_run(a):
    out = Path(a.out).resolve()
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    env = dict(os.environ)
    env["QT_QPA_PLATFORM"] = "offscreen"  # belt and braces: the tool forces it itself before the application starts
    cmd = [str(Path(a.tool).resolve()), *([a.program] if a.program else []), "--out", str(out), "--dry-run", "--round4-only", "--timeout-s", "540"]
    if a.models_dir:
        cmd += ["--models-dir", str(Path(a.models_dir).resolve())]
    try:
        r = subprocess.run(cmd, env=env, timeout=580, capture_output=True, text=True, errors="replace")
        print((r.stdout + r.stderr).strip()[-4000:])
        print(f"tool exit={r.returncode}")
    except subprocess.TimeoutExpired:
        print("screenshot plan: FAIL the dry-run did not finish in 580 s")
        return 1
    a.plan = str(out / "plan.json")
    return cmd_plan_check(a)


# ---- self-test -----------------------------------------------------------------------------------------------------

def tiny_png(seed, w=6, h=4):
    rows = b""
    for y in range(h):  # filter byte 0, then RGB pixels that differ by seed and position (never one colour)
        rows += b"\x00" + b"".join(bytes(((seed * 37 + x * 11 + y * 5) % 256, (seed * 13 + x) % 256, (y * 70 + seed) % 256))
                                   for x in range(w))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def synthetic_capture(raw):
    """A synthetic raw capture (MG-302 window states + every Round 4 surface) for the self-test; labelled actual only
    because the check needs that field; it lives in a temporary folder and is never committed."""
    shots = []
    seed = [0]

    def add(shell, kind, subject, theme, **tags):
        seed[0] += 1
        name = re.sub(r"[^A-Za-z0-9-]+", "_", f"{shell}-{kind}-{subject}-{theme}")[:90] + f"-{seed[0]}.png"
        data = tiny_png(seed[0])
        (raw / name).write_bytes(data)
        s = {"file": name, "shell": shell, "kind": kind, "subject": subject, "state": f"synthetic {subject}", "theme": theme,
             "method": "synthetic self-test fixture", "label": "actual", "platform": "windows", "width": 6, "height": 4,
             "device_pixel_ratio": 1, "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(), "blank": False}
        s.update(tags)
        shots.append(s)

    for theme in sorted(THEMES):
        add("classic", "window", "window", theme)
        for ws in ("compose", "edit", "arrange", "analyze", "history"):
            add("studio2", "window", f"page:{ws}", theme)
        for sid in R4_SURFACES:
            if sid in R4_THEMED or theme == "light":
                add("round4", "r4-dialog", sid, theme, r4_surface=sid)
    capture = {"schema_version": 1, "generator": "tests/tools/screenshot_inventory.cpp", "captured_at_utc": "2026-12-02T00:00:00Z",
               "platform": "windows", "qt_version": "6.x", "style": "windows11", "system_color_scheme": "light",
               "remote_session": True, "screen": {"logical_dpi": 96, "device_pixel_ratio": 1, "width": 1920, "height": 1080},
               "screens": 1, "renderer": "synthetic", "mode": "capture", "shots": shots, "notes": [], "errors": []}
    (raw / "capture.json").write_text(json.dumps(capture, indent=2), encoding="utf-8")
    return capture


def cmd_self_test(_a):
    tmp = Path(tempfile.mkdtemp(prefix="mg609-selftest-"))
    try:
        raw = tmp / "raw"
        raw.mkdir()
        capture = synthetic_capture(raw)
        ev = tmp / "native-20261202T000000Z"
        ns = argparse.Namespace(raw=str(raw), evidence=str(ev), feature="MG-609", budget_bytes=BUDGET)
        cmd_build(ns)
        errs, _ = check_manifest(ev / "manifest.json", "MG-609")
        if errs:
            print("ERROR the valid synthetic manifest fails:", errs[:5])
            print("screenshot_inventory selftest: FAIL")
            return 1
        base_manifest = load_json(ev / "manifest.json")
        defects = []

        def variant(name, mutate, budget=BUDGET):
            d = tmp / f"defect-{len(defects)}"
            shutil.copytree(ev, d)
            m = copy.deepcopy(base_manifest)
            mutate(m, d)
            (d / "manifest.json").write_text(json.dumps(m, indent=2), encoding="utf-8")
            errs, _ = check_manifest(d / "manifest.json", "MG-609", budget)
            defects.append((name, bool(errs), errs[:1]))

        def drop(m, d, pred):
            keep = []
            for s in m["shots"]:
                if pred(s):
                    if (d / s["file"]).exists():
                        (d / s["file"]).unlink()
                else:
                    keep.append(s)
            m["shots"] = keep
            m["counts"]["shots"] = len(keep)

        def hash_mismatch(m, d):
            f = next(s["file"] for s in m["shots"] if s["committed"])
            (d / f).write_bytes((d / f).read_bytes() + b"x")

        def missing_reason(m, d):
            r = next(r for r in m["round4_coverage"] if not r["captured"])
            r["reason"] = ""

        def abs_path(m, d):
            m["run_notes"] = [{"shell": "round4", "what": "x", "outcome": "C:\\Users\\someone\\tmp"}]

        def review_passed(m, d):
            m["human_visual_review"] = "passed"

        def missing_surface(m, d):
            drop(m, d, lambda s: s.get("r4_surface") == "local_offer")

        def missing_theme(m, d):
            drop(m, d, lambda s: s.get("r4_surface") == "command_palette" and s["theme"] == "dark")
            m["round4_surfaces"]["command_palette"] = [s["file"] for s in m["shots"] if s.get("r4_surface") == "command_palette"]

        def stray_png(m, d):
            (d / "stray.png").write_bytes(tiny_png(999))

        def planned_entry(m, d):
            m["shots"][0]["planned"] = True

        variant("hash mismatch", hash_mismatch)
        variant("missing reason", missing_reason)
        variant("absolute path", abs_path)
        variant("owner review not pending", review_passed)
        variant("missing Round 4 surface", missing_surface)
        variant("missing theme", missing_theme)
        variant("uncommitted PNG present", stray_png)
        variant("budget exceeded", lambda m, d: None, budget=10)
        variant("dry-run entry in a manifest", planned_entry)
        # Plan checks: a complete synthetic plan passes; a missing surface and a written image fail.
        plan = {"mode": "dry-run", "platform": "offscreen", "errors": [],
                "shots": [{k: v for k, v in s.items() if k not in ("sha256", "bytes", "label", "blank")} | {"planned": True}
                          for s in capture["shots"]]}
        pdir = tmp / "plan"
        pdir.mkdir()
        p_errs, _ = check_plan(plan, pdir)
        p_missing = copy.deepcopy(plan)
        p_missing["shots"] = [s for s in p_missing["shots"] if s.get("r4_surface") != "guided_tour"]
        e1, _ = check_plan(p_missing, pdir)
        defects.append(("plan missing surface", any("guided_tour not planned" in e for e in e1), e1[:1]))
        (pdir / "x.png").write_bytes(tiny_png(5))
        e2, _ = check_plan(plan, pdir)
        defects.append(("plan wrote an image", any("wrote an image" in e for e in e2), e2[:1]))
        ok = True
        for name, detected, first in defects:
            print(f"defect {name}: {'detected' if detected else 'MISSED'} {first}")
            ok &= detected
        # The synthetic plan lacks the Panels/Settings/tour/catalogue entries of a real dry-run; only surface rules are
        # compared above. Its surface coverage must be complete.
        if any("Round 4 surface" in e for e in p_errs):
            print("ERROR the complete synthetic plan reports a missing surface:", p_errs[:3])
            ok = False
        if not ok:
            print("screenshot_inventory selftest: FAIL")
            return 1
        print(f"screenshot_inventory selftest: all {len(defects)} defects detected")
        return 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("capture")
    c.add_argument("--tool", required=True)
    c.add_argument("--program", default=None)
    c.add_argument("--raw", required=True)
    c.add_argument("--models-dir")
    c.add_argument("--timeout", type=int, default=900)
    b = sub.add_parser("build")
    b.add_argument("--raw", required=True)
    b.add_argument("--evidence", required=True)
    b.add_argument("--feature", choices=sorted(EVIDENCE), default="MG-302")
    b.add_argument("--budget-bytes", type=int, default=BUDGET)
    k = sub.add_parser("check")
    k.add_argument("--manifest")
    k.add_argument("--feature", choices=sorted(EVIDENCE))
    pr = sub.add_parser("plan-run")
    pr.add_argument("--tool", required=True)
    pr.add_argument("--program", default=None)
    pr.add_argument("--out", required=True)
    pr.add_argument("--models-dir")
    pc = sub.add_parser("plan-check")
    pc.add_argument("--plan", required=True)
    sub.add_parser("self-test")
    a = ap.parse_args()
    if a.cmd == "capture" and a.timeout > 900:
        sys.exit("timeout above 15 minutes refused")
    if a.cmd == "check" and a.manifest and not a.feature:
        a.feature = load_json(a.manifest).get("feature", "MG-302")
    return {"capture": cmd_capture, "build": cmd_build, "check": cmd_check, "plan-run": cmd_plan_run,
            "plan-check": cmd_plan_check, "self-test": cmd_self_test}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
