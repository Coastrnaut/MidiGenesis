# Implementation Plan: Native screenshot re-capture

**Branch**: `609-mg-609-native-screenshot-re-capture` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/609-mg-609-native-screenshot-re-capture/spec.md`

## Summary

Extend the MG-302 native screenshot inventory (tests/tools/screenshot_inventory.cpp + scripts/screenshot_inventory.py)
with a Round 4 pass in the Studio 2.0 shell, a feature profile in the manifest build (MG-609 manifests under
`.autonomy/evidence/MG-609/native-*/`, coverage against inventory.json AND ia-catalogue.json), a dry-run mode that
forces the offscreen platform and writes `plan.json` instead of PNGs, a `plan-check` and a `self-test` subcommand,
and a CTest that runs the dry-run plus plan-check. The real capture is not run by this feature; the lead runs it with
the owner's agreement (docs/round4/screenshots.md).

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 (stdlib only, `-I`)

**Primary Dependencies**: Qt 6 Widgets (tool only; links mg_gui like before), no new library

**Storage**: Files: raw capture folder outside git (`build/...`), evidence folder `.autonomy/evidence/MG-609/native-<stamp>/`
(manifest.json, README.md, PNGs within 5 MB)

**Testing**: CTest `ux.screenshot_inventory_plan` (dry-run + plan-check, RUN_SERIAL), `governance.screenshot_inventory`
(check, extended), `governance.screenshot_inventory_selftest` (synthetic manifests + injected defects)

**Target Platform**: Windows x64; capture on the native "windows" platform; dry-run on "offscreen"

**Project Type**: desktop app test tool + governance script

**Performance Goals**: dry-run under 10 minutes (settle delays scaled down in dry-run); capture under the 15-minute
hard timeout

**Constraints**: never show a window from an agent or CTest; no network object, no socket, no key; Qt-free core
untouched; no ledger edits

**Scale/Scope**: ~18 Round 4 surface groups; Round 4 coverage rows for ~150 catalogue page/tab/panel/dock/dialog items

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake/Qt 6; no new toolchain |
| II Local-first, offline core | Pass: tool uses mocks only; mg_core unchanged and Qt-free |
| III Safe optional integrations | Pass: provider seams injected with labelled mocks; no real provider |
| V Test-first evidence | Pass: red-phase log of plan-check/self-test before implementation; CTests registered |
| VI Honest quality | Pass: captures labelled actual only from the native platform; dry-run writes no image; owner review pending |
| VII Privacy | Pass: path-leak checks kept; file pickers pointed at a neutral folder; empty credential store |
| Studio 2.0 durable composition | Pass: the tool edits nothing durable (temporary workspace) |

Post-design re-check: unchanged (pass).

## Design

### Tool (tests/tools/screenshot_inventory.cpp)

- New flag `--dry-run`: before QApplication, `qputenv("QT_QPA_PLATFORM","offscreen")`; refuses if the platform is
  not offscreen after start; `Capture::savePixmap` records the planned shot (`planned: true`, no file write, no hash)
  and the run writes `plan.json` (same top-level fields, `mode: "dry-run"`, `shots` = planned captures). Settle delays
  scaled by 0.25 in dry-run.
- New flag `--round4-only` (dry-run convenience for tests; skips the MG-302 passes) — the lead's capture always runs
  all passes.
- New function `runRound4(Capture&, QTemporaryDir&)`: one Studio 2.0 window per scenario with an injected
  `StudioAiConnection` mock seam (`setModelsPortFactory` scripted failure, `setDetectRunner` scripted Found/NoServer):
  1. start screen (offer pending) x3 themes; guided tour step 1..7 (light) and step 1 x3 themes;
  2. Compose with AI -> (detect NoServer) Connect Claude dialog, empty key x3 themes; mock failure -> start screen with
     the announced fallback x3 themes; offline -> connection status indicator (light);
  3. second window, detect Found -> local model offer dialog x3 themes;
  4. main window: Studio pages Create/Edit/Arrange/Review in Simple and Professional x3 themes; every Review section
     (light); level toggle; Panels tab per group (first anchor open, light) and Panels x3 themes; command palette x3
     themes; Settings window per section (light) and first section x3 themes; AI activity view; contextual AI actions
     menu (built for the first attached editor, grabbed as a popup) and toolbar; composer session tab with the tools
     checkbox; Roles panel role settings with the cost note; AI song flow panel.
  Each shot carries `catalogue_id` (ia-catalogue id) or `r4_surface` (one of the 18 surface ids of MG-608).
- Every scenario ends with the MG-302 no-network-object check.

### Script (scripts/screenshot_inventory.py)

- `build --feature MG-609` (default MG-302): adds `round4_coverage` rows (catalogue page/tab/panel/dock/dialog items in
  studio2, not retired: captured via `catalogue_id`/`inventory_id`, else a reason from `R4_REASONS`, else a generic
  reason by kind), `round4_surfaces` (18 ids -> files), `human_visual_review: "owner-pending (MG-609)"`.
- `check`: MG-302 as before; then MG-609 latest manifest if present (shared shot/hash/budget/path rules + Round 4
  rules), else prints the pending line. Final OK line keeps `screenshot_inventory: OK` prefix.
- `plan-check --plan FILE`: every R4 surface planned, every Round 4 coverage row planned or with a reason, no PNG
  written, mode dry-run, no path leaks.
- `self-test`: builds synthetic raw captures in a temp dir (tiny PNGs written with zlib), builds an MG-609 manifest,
  checks it passes, injects 8 defects, each must fail.

## Project Structure

### Documentation (this feature)

```text
specs/609-mg-609-native-screenshot-re-capture/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/screenshot-inventory-cli.md
└── checklists/
```

### Source Code (repository root)

```text
tests/tools/screenshot_inventory.cpp     # Round 4 pass, --dry-run, --round4-only
scripts/screenshot_inventory.py          # --feature, plan-check, self-test, MG-609 check
tests/CMakeLists.txt                     # ux.screenshot_inventory_plan, governance.screenshot_inventory_selftest
docs/round4/screenshots.md               # lead's commands; owner review pending
```

**Structure Decision**: extend the existing tool and script (brief); no new executable.

## Complexity Tracking

None.
