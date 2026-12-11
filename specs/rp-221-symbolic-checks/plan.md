# Implementation Plan: Symbolic checks (RP-221)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp-221-symbolic-checks.md`, holding the
check list S01-S12 (level, rule, declared input, overlap with registered entries, executor slot), 24 planted fixtures
(one pass and one fail per check) as exact event tables, the labels, the validity rule and an empty report. Executor
binding happens on the released binaries before the research lead commits the list. The run is later, after T6.

## Technical Context

**Language/Version**: none (Markdown)
**Primary Dependencies**: steer.md 844e3741f §8 item 12; steer12-6 §5 item 13 and §4 Q7 (OPP-21); E07 and E49 entries
(read only, for overlap notes); released binaries' documented commands (at binding)
**Storage**: Markdown; fixture files at run time under the gitignored `out/` tree (hashes committed)
**Testing**: quickstart greps
**Constraints**: outcome blind; holdout pruned; 0 USD; no build, token, binary run, provider call or commit now; no
checker code by research; no edit to frozen or registered files
**Scale/Scope**: 12 checks, 24 fixtures; songs only from the lead's list

## Constitution Check

| Principle | Check |
|---|---|
| IV | Checks are MIDI-correctness checks on events and score. Pass |
| V | Planted pass and fail per check before use; list committed first. Pass |
| VI | No quality claim; checks named with their limits. Pass |
| VII | Synthetic fixtures. Pass |
| Scope | Research writes no product or checker code. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-221-symbolic-checks/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/after-t6/rp-221-symbolic-checks.md   # protocol now; report at run
```

**Structure Decision**: beside the other after-T6 protocols.

## Complexity Tracking

None.
