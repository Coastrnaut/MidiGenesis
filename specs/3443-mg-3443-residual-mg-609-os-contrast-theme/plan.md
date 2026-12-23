# Implementation Plan: MG-3443 Observed Windows contrast theme kept apart from the screenshot run's own themes

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The capture tool writes two new run fields, `studio_themes` (the fixed list it applies) and `os_contrast` (the observed
Windows contrast state, read only). `mg_repo_check screenshot-inventory build` copies both into the manifest (an old
capture record gives "not observed"), `check` validates them when present and refuses a manifest with only one, and
`self-test` plants three mix-ups. A new CTest name ties the self-test to this feature.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: capture tool `tests/tools/screenshot_inventory.cpp` (run record `root[...]` lines 1254-1268, themes list lines 408 and 669, `<windows.h>` already included at line 80); `tools/repo_check/checks/screenshot_inventory.cpp` (`kThemes` line 41, `kReadme609` lines 113-130, `cmdBuild` line 418 with the run-field copy loop line 477, `checkManifest` line 630, `syntheticCapture` line 941, `variants()` line 1026, `selfTestIn` line 1099); the same `SPI_GETHIGHCONTRAST` call as `src/gui/mainwindow.cpp` lines 1362-1366 | **Storage**: capture.json, plan.json, manifest.json

**Testing**: CTest `backlog.mg_3443.ac01` via `mg_add_repo_check` in `tests/repo_check/batches/r6-271.cmake` (beside `governance.screenshot_inventory_selftest`, line 26, inside `if(MIDIGENESIS_BUILD_QT)`)

**Target Platform**: Windows x64 (native capture); the check and self-test run on every platform | **Project Type**: test tool plus repository check (no product code)

**Performance Goals**: none | **Constraints**: no recorded manifest, PNG or README under `.autonomy/evidence/` changes; the tool never changes the Windows setting; no product file changes; no CHART input

**Scale/Scope**: about 1.5 h; no split

## Constitution Check

II PASS (recorded evidence unchanged; old manifests valid). V PASS (planted mix-ups, test fails when the rules are removed). Offline PASS. Qt-free core PASS (no mg_core change; the tool already links Qt). Post-design PASS.

## Design

- **Capture tool** (`tests/tools/screenshot_inventory.cpp`, after line 1264): `root["studio_themes"] = ["dark","high-contrast","light"]` (sorted, the same three as line 408). `root["os_contrast"]`:
  - Windows, native run: `HIGHCONTRASTW hc{}; hc.cbSize = sizeof(hc); SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0)`; on success `{observed: true, on: (hc.dwFlags & HCF_HIGHCONTRASTON) != 0, scheme: hc.lpszDefaultScheme reduced to its last component without folders or extension (Windows may report a theme file path; the manifest's `pathLeak` rule refuses paths) or null when empty, source: "SPI_GETHIGHCONTRAST"}`; on failure `{observed: false, on: null, scheme: null, source: "unavailable", reason: "the system query failed"}`.
  - Dry run (offscreen) or off Windows: `{observed: false, on: null, scheme: null, source: "unavailable", reason: "offscreen dry run" | "not a Windows host"}`.
- **Build** (`cmdBuild`): after the copy loop, `studio_themes` = the capture's value when present, else the sorted `kThemes`; `os_contrast` = the capture's value when present, else `{observed: false, on: null, scheme: null, source: "unavailable", reason: "not recorded by this capture"}`. `kReadme609` gains the line "Shot themes are the studio's own three themes; the Windows contrast state during the run is recorded separately in `os_contrast`."
- **Check** (`checkManifest`), only when either key is present:
  - both keys present, else "manifest has studio_themes or os_contrast without the other";
  - `studio_themes` is a list equal to `kThemes` as a set and as a sorted list, else "studio_themes must be exactly dark, high-contrast, light";
  - `os_contrast` is an object; `observed` a boolean; `source` "SPI_GETHIGHCONTRAST" or "unavailable"; when observed: `on` a boolean and `scheme` a string or null; when not observed: `on` and `scheme` null and `reason` a non-empty string. Otherwise "os_contrast is malformed: <what>".
- **Self-test**: `syntheticCapture` gains `studio_themes` and an observed `os_contrast` {observed true, on false, scheme null, source "SPI_GETHIGHCONTRAST"}; three variants: "os contrast in the studio theme list" (`studio_themes` gains "os-high-contrast"), "os contrast malformed" (`os_contrast.on` = "yes"), "os contrast without studio themes" (`studio_themes` removed).

Notes from analyze: both theme loops (lines 408 and 669) always apply all three studio themes, also under `--round4-only`, so the fixed list is the list each run applied. `plan-check` (`cmdPlanCheck` line 902) is unchanged and ignores the two fields in plan.json; `ux.screenshot_inventory_plan` stays the regression for the dry run.

## Files

| File | Change |
|------|--------|
| `tests/tools/screenshot_inventory.cpp` | two run fields (read only) |
| `tools/repo_check/checks/screenshot_inventory.cpp` | build copy, README line, check rules, synthetic capture, three variants |
| `tests/repo_check/batches/r6-271.cmake` | `backlog.mg_3443.ac01` |

## Tests and planted faults

- `backlog.mg_3443.ac01`: `mg_repo_check screenshot-inventory self-test`, PASS `defect os contrast in the studio theme list: detected`, FAIL_REGULAR_EXPRESSION `MISSED|selftest: FAIL`, TIMEOUT 120. Planted faults = the three variants; with the check rules removed they print `MISSED` and the test fails (the ledger's planted-out case).
- Regression: `^(governance\.screenshot_inventory|governance\.screenshot_inventory_selftest|ux\.screenshot_inventory_plan)$` (the committed MG-302 and MG-609 manifests have neither key and stay valid).

## Proposed splits

None.

## Complexity Tracking

None.
