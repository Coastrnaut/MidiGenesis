# Implementation Plan: The check for colour-only states judges the words that the window shows

**Branch**: `feat/g18-small-faults-2` (MG-5345) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

One small header holds the words; the two views, the spoken text and the check read them there.

## Technical Context

C++20; the header is Qt-free. No new dependency between parts of the program (arrange and gui use timeline already), nothing stored, no network.
Testing: the core checks of the cues and of the overlay, the window tests of both panels.

## Constitution Check

Principles I to V: pass (offline; core without Qt; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `include/midigenesis/timeline/status_words.h` (new) | the phrase for older work, the two of the approvals list, the statuses |
| FR-001, FR-005 | `src/arrange/agent_overlay.cpp`, `src/arrange/accessible_arrangement.cpp`, `src/gui/agent_overlay_panel.cpp`, `src/gui/approval_inbox_panel.cpp` | read the words there, same text as before |
| FR-002, FR-003 | `src/timeline/cues.cpp` | the overlay's states from that list; new surface approvals.status |
| FR-004 | none | the check exists; it judges the new states too |

## Project Structure

`specs/5345-mg-5345-cue-audit-shown-words/` (spec, plan, research, contracts/shown-words.md, quickstart, tasks, checklists); the files above;
`tests/core_standalone/noncolor_cues_check.cpp`, `agent_overlay_check.cpp`, `tests/gui/test_agent_overlay_panel.cpp`,
`test_approval_inbox_panel.cpp`. No data-model.md: nothing is stored.
