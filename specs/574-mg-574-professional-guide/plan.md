# Implementation Plan: MG-574 Professional guide

**Branch**: `574-mg-574-professional-guide` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Write `docs/guides/professional.md`: Professional level and workspaces; piano roll (active track and layers, ghost
context, focus and multi-track scope, overlap selection, piano keyboard, grid and snap, zoom, selection, note creation,
move and resize, clipboard, velocity and expression lanes, guides, drum lanes, proposal overlay); arrangement timeline
and lanes (sections, tracks, harmony, motif, energy); versions (undo, branch switch, merge with conflicts, restore,
history search, promotion, storage); alternatives; shortcuts. Each `###` section cites registered tests (TRACE).
Register `docs.round3_guide_mg574`; link it from the quickstart.

## Technical Context

**Language/Version**: Markdown; existing Python checker (TRACE section)
**Primary Dependencies**: keyboard map, UX inventory, ctest test list
**Testing**: `docs.round3_guide_mg574`, `docs.round3_guides_negative` (TRACE mutation), `docs.check` links
**Target Platform**: Windows x64
**Project Type**: documentation
**Constraints**: no invented menu paths; offline; no provider-session topics
**Scale/Scope**: one guide (~250 lines)

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Pass: red phase before the guide; TRACE rule enforced |
| VI Honest claims | Pass: unhosted panels and missing UI labelled; no listening or usability claims |
| Studio 2.0 rules | Pass: describes the existing single commit path, locks and approvals |

Post-design: pass.

## Project Structure

```text
docs/guides/professional.md      # new
docs/guides/quickstart.md        # link to the professional guide
tests/CMakeLists.txt             # foreach list gains 574
.autonomy/evidence/MG-574/       # red/green logs
```

## Complexity Tracking

None.
