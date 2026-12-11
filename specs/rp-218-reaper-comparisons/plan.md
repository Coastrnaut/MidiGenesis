# Implementation Plan: REAPER comparisons (RP-218)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`, holding
the comparison list (C1-C8, each mapped to N2', IDEA-08, IDEA-09 or IDEA-11), the fixture list (F01-F12 by event
class), the tolerances and outcome labels, the receipt fields read from MG-1156, and an empty report section. The
research lead commits it; that sha goes into the report header before the first run. The run is later: after T6,
MG-1156, MG-1090 (and MG-1157/1158 for C6/C7) and the owner's REAPER install and licence decision. Asks go to
`handoff.md`.

## Technical Context

**Language/Version**: none (Markdown); receipts read with `sha256sum` and plain file comparison at run time
**Primary Dependencies**: steer.md 844e3741f §3, §8 item 9; steer12-6-research-input.md §1 row 48, §5 item 10; steer.md
93335f23b rows 8, 45, 46, 48; alloc-eng.md MG-1156..1159; E07 event classes (experiments-r6.md, read only)
**Storage**: Markdown in the repository
**Testing**: quickstart greps (origin mapping, tolerance and label per comparison, no run value)
**Constraints**: outcome blind; holdout pruned; 0 USD; no install, purchase, build, token, binary run or commit; no
manual DAW step; no edit to frozen or registered files
**Scale/Scope**: 8 comparisons, 12 synthetic fixtures; MIDI-lane derivatives only from a lead list

## Constitution Check

| Principle | Check |
|---|---|
| I | Windows is the run platform; nothing built here. Pass |
| II | Offline; no provider call; host work is local and scripted. Pass |
| IV | Comparisons test MIDI correctness through an independent reader (the host). Pass |
| V | Every run row cites a receipt; list committed before the run. Pass |
| VI | No host claim without a sandbox receipt; `export_not_host` labelled; no Live claim. Pass |
| VII | Synthetic fixtures; no copied music. Pass |
| Workflow | Research implements nothing in product code. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-218-reaper-comparisons/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md   # protocol now; report section filled at run
```

**Structure Decision**: one folder `after-t6/` for the five after-T6 protocols (RP-218..222), one file each.

## Complexity Tracking

None.
