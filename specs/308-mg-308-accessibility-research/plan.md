# Implementation Plan: MG-308 Accessibility research

**Branch**: `worktree-agent-a942cfb8dfc64f914` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Deliver `docs/round3/research/accessibility.md`: (1) a native Windows/Qt Widgets desktop checklist (20+ items) mapping
WCAG 2.2 AA criteria (via WCAG2ICT) and platform requirements (UI Automation, Narrator, contrast themes, reduced
motion) to measurable criteria, Qt mechanisms, labelled tests and owning features; (2) a contrast table computed from
the theme constants in `src/gui/mainwindow.cpp` and the note-alpha rule in `src/gui/editors.cpp`, which the checker
recomputes with the WCAG formula. Register S335..S344. Add an MG-308 checker profile and self-test cases.

## Technical Context

**Language/Version**: Python 3.10+ standard library; Markdown.
**Primary Dependencies**: shared checker; evidence verification reused from the MG-305 profile.
**Storage**: register S335..S344; note under `docs/round3/research/`.
**Testing**: CTest `research.round3_mg308`; self-test cases.
**Target Platform**: Windows x64, Qt 6.5+ baseline.
**Project Type**: research documentation + governance tooling; no product code.
**Performance Goals**: checker < 10 s.
**Constraints**: design targets, not conformance; manual checks labelled manual; no screenshots claimed.
**Scale/Scope**: 20+ checklist items; about 12 contrast rows.

## Constitution Check

| Principle | Status |
|---|---|
| II Offline | Pass. |
| III Modular | Pass: no product code; future high-contrast detection belongs to GUI, never mg_core. |
| V Test-first | Pass: self-test red first. |
| VI Honest claims | Pass: computed ratios labelled calculations; manual reviews not performed here; no conformance claim. |
| VII Provenance | Pass: W3C/Qt/Microsoft content paraphrased. |

Re-check after design: pass.

## Project Structure

```text
docs/round3/research/accessibility.md
docs/research/sources.json, source-register.md   # + S335..S344
scripts/round3_research_check.py                 # + MG-308 profile (WCAG contrast recomputation)
tests/scripts/test_round3_research_check.py      # + MG-308 cases
tests/CMakeLists.txt                             # + research.round3_mg308
.autonomy/evidence/MG-308/
```

## Complexity Tracking

None.
