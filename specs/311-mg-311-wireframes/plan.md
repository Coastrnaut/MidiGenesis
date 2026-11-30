# Implementation Plan: MG-311 Wireframes

**Branch**: `worktree-agent-ac0778c3a71955abc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Hand-written layout specifications for seven screens (five workspaces, first-run, recovery) in
`docs/round3/ux/wireframes/screens.json` are rendered by a committed standard-library script into 14 original SVGs
(1280x720 and 1920x1080) with numbered callouts and an in-image annotation legend, plus a companion Markdown table.
The checker validates dimensions, the conceptual label, header elements, callout/annotation matching, capability
references (MG-309 map), required keywords, minimum font size, neutral palette and render freshness. A negative
self-test seeds each defect class.

## Technical Context

**Language/Version**: Python 3.10+ standard library (xml.etree for parsing).

**Primary Dependencies**: none; reuses `scripts/ux_capability_check.py` parsing of the capability map.

**Storage**: docs/round3/ux/wireframes/{screens.json,*.svg}, docs/round3/ux/wireframes.md.

**Testing**: CTest `ux.wireframes`, `ux.wireframes_negative` (Release and core-only).

**Target Platform**: any; SVG viewable in a browser.

**Project Type**: design artifacts.

**Performance Goals**: render + check under 5 s.

**Constraints**: original shapes only; neutral greys; 12 px minimum text; no network; no claim of built UI.

**Scale/Scope**: 7 screens x 2 sizes, 5-10 annotations per screen.

## Constitution Check

| Principle | Status |
|---|---|
| II/III | Pass: no product code; script is a dev tool. |
| V | Pass: red-phase log before wireframes; negative self-test; freshness check prevents hand-edited drift. |
| VI | Pass: every SVG labelled conceptual; no screenshots; no usability claim. |
| VII | Pass: original shapes; sources S387 (SVG), S388 (WCAG target/contrast targets), S382 (views). |

Post-design re-check: pass.

## Project Structure

```text
docs/round3/ux/wireframes/screens.json            # layout specs (hand-written)
docs/round3/ux/wireframes/<screen>-<w>x<h>.svg    # 14 rendered files
docs/round3/ux/wireframes.md                      # companion: rules, screen list, annotation tables (rendered section)
docs/round3/research/wireframes.md                # research notes
scripts/ux_wireframes.py                          # render | check
tests/scripts/test_ux_wireframes.py               # negative self-test
tests/round3_ux.cmake                             # + ux.wireframes, ux.wireframes_negative
```

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Layout spec + renderer instead of 14 independent SVG files | Keeps two sizes consistent and makes the responsive rule explicit and testable | Fourteen independently edited SVGs drift and cannot be checked for consistent annotations |
