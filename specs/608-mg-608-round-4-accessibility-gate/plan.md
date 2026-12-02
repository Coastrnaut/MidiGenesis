# Implementation Plan: MG-608 Round 4 accessibility gate

**Branch**: `608-mg-608-round-4-accessibility-gate` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/608-mg-608-round-4-accessibility-gate/spec.md`

## Summary

A new offscreen Qt test, `tests/gui/test_round4_accessibility_gate.cpp` (picked up by the tests/gui glob; RUN_SERIAL),
opens each of the 15 Round 4 surfaces (18 surface ids) in a named state and runs seven rule families on it: initial focus, Tab
reachability, traps, reading order (dialogs), names (MG-529 `namingDefects`), input descriptions (exposed
`QAccessible::Description`) and per-widget text contrast in the light, dark and high-contrast token palettes (MG-533
`tokenPalette`, WCAG 2.2 relative luminance). It prints one `surface <id>: ...` line per surface and one line per
finding, and fails on any finding. Findings of the red run are fixed in `src/gui` (names, descriptions, Tab order,
default focus). `docs/round4/accessibility-gate.md` reports each surface's result and counts, the owner checks
(pending) and limitations; `scripts/round4_accessibility_gate_check.py` checks the report against the surface list in
the test source, the owner rows (pending) and the MG-541 claim patterns (CTest `governance.round4_accessibility_gate`
and `_negative`). The MG-541 test is unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Qt 6 Widgets/Test; Python 3 standard library

**Primary Dependencies**: `mg_gui` (studio window and dialogs), `accessible_naming.h`, `theme_palette.h`

**Storage**: none (temporary settings per test)

**Testing**: CTest `test_round4_accessibility_gate` (offscreen, RUN_SERIAL, 600 s), `governance.round4_accessibility_gate`
(+ `_negative`), regression: `test_accessibility_gate`, `test_accessible_naming`, `test_first_run_accessibility`,
the Round 4 surface tests (`test_start_screen`, `test_connect_claude_dialog`, `test_command_palette`,
`test_settings_window`, `test_guided_tour`, `test_panels_tab`, `test_studio_pages`, `test_composer_role_tools`)

**Target Platform**: Windows x64, offscreen platform (never shown on the owner's screen)

**Constraints**: no provider contact (connection dialogs opened with mocks or directly); core untouched

**Scale/Scope**: 18 surface ids x 7 rule families x 3 themes for contrast

## Surfaces (id, how opened, state, default focus)

| Id | Opened by | State | Default focus |
|---|---|---|---|
| start_screen | `StudioShell::openStartScreen` | offer pending | Compose with AI |
| connect_claude | Compose with AI with a MOCK loopback port without a model | key empty, Advanced collapsed | key field |
| local_offer | Compose with AI with a MOCK loopback model | offer shown | Use local model |
| connection_status | status indicator and the start screen after a MOCK fallback | fallback announced | Compose offline |
| ai_song_flow | File > Compose with AI | Brief step | (panel) |
| context_ai_actions | contextual AI toolbar | provider unavailable | (panel) |
| ai_activity | AI activity view | empty | (panel) |
| page_create / page_edit / page_arrange / page_review | Ctrl+1..Ctrl+4 | Simple level | (page) |
| panels_tab | Ctrl+Tab, one anchor open | help header shown | (tab) |
| command_palette | Ctrl+K | empty query | query field (one-field popup: Escape exit rule) |
| settings_window | Ctrl+, | first section | a control inside the window (MG-601 documents no default) |
| level_switch | header `levelToggle` button | Simple | (control) |
| guided_tour | Help > Guided tour | step 1 | Next |
| composer_tools | composer Session tab | tools checkbox on | (panel) |
| roles_cost_note | Roles panel settings view | cost note shown | (panel) |

Panel-type surfaces are checked as subtrees of the main window; dialogs and windows as their own windows.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass |
| II Offline deterministic core | Pass: GUI only; mocks for connection states; no network |
| III Safe optional integrations | Pass: no provider contacted |
| IV MIDI correctness | Not affected |
| V Test-first evidence | Pass: red run log with the findings before fixes |
| VI Honest claims | Pass: automation labelled; owner Narrator/high-contrast/Axe rows pending; claim checker |
| VII Provenance/privacy/license | Pass: no external material |
| Studio 2.0 durable composition | Not affected (no song edits) |

Re-check after design: unchanged (pass).

## Project Structure

```text
specs/608-mg-608-round-4-accessibility-gate/{plan,research,data-model,quickstart,tasks}.md, contracts/gate-report.md
tests/gui/test_round4_accessibility_gate.cpp       # new gate test
tests/CMakeLists.txt                               # RUN_SERIAL/TIMEOUT, governance checker registration
scripts/round4_accessibility_gate_check.py         # report checker (+ --self-test)
docs/round4/accessibility-gate.md                  # report
src/gui/*.cpp                                      # fixes for findings
.autonomy/evidence/MG-608/                         # red and green logs
```

## Complexity Tracking

None.
