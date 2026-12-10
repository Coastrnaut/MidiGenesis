# Implementation Plan: RC1 stage 2 registered analysis and report (RP-031, rescoped)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now (outcome blind): one research file, `docs/lab/research-review-audit/rp-031/fill-record.md`, holding (1) the
skeleton pin (sha256 of `rp031-report.md` at 80cbdef5a), (2) a slot inventory per table with its §5 filling step and
source type, (3) the method-8 pins and their recompute command, (4) an empty trace table and (5) an empty non-writer
review sheet. After T6: run §5 steps 1-17 offline on the frozen binaries, fill the report's empty slots only, write a
trace row per number, re-check the pins, and get a non-writer PASS. The ledger status is the research lead's.

## Technical Context

**Language/Version**: none (Markdown); receipts with `sha256sum`, `git show <rev>:<path>`, `grep`
**Primary Dependencies**: `rp031-report.md` (80cbdef5a), `rp031-protocol.md`, `rp031-stage1-commands.md`,
`paid-supplement-draft.md`; bin-root manifest `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`; freeze
commit 3190b5597; steer.md 844e3741f §8
**Storage**: Markdown in the repository; released run files stay in MidiGenesis-out (cited by path and sha256)
**Testing**: quickstart recounts and recomputes
**Target Platform**: Windows x64 (frozen binaries, post-T6 steps only)
**Constraints**: outcome blind before T6; holdout pruned; 0 USD; no build, binary run, token, ctest or send before T6;
no edit to registered or frozen texts; no commit (the research lead commits)
**Scale/Scope**: one report of about 12 tables; 30 briefs x 4 arms plus C2, variance and R

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build; post-T6 steps use the frozen offline binaries only; no network. Pass |
| V | Every number traced to a file and sha256 (FR-004). Pass |
| VI | Exploratory framing kept; "unknown (reason)" instead of invented values; method-8 label kept. Pass |
| VII | No prompt/answer text or key material committed; outputs stay in the private out repo. Pass |
| Workflow | Research implements no product change. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-031-rc1-stage2-report/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-031/fill-record.md   # deliverable now
docs/lab/paper/v2/rp031-report.md                      # filled after T6 (empty slots and status line only)
```

**Structure Decision**: a per-feature folder under research-review-audit, as RP-200..202.

## Complexity Tracking

None.
