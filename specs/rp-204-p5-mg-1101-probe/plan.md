# Implementation Plan: P5 and MG-1101 probe protocol check (RP-204, CR-24)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-204-p5-mg-1101-probe/spec.md`

## Summary

Write one research check record, `docs/lab/research-review-audit/lanes/p5-check.md`, that verifies the lead's committed
P5 protocol (`docs/lab/engineering/runs/p5-protocol.md`, main beedadd2d) against CR-24: protocol sha before first send,
the MG-1101 probe's funding line, the named no-send test log with sha256, the "cost and process only, not evidence"
label, and a grep receipt of 0 P5 values in RC1 and study text. Conditions that need the lead's first-send report, a
passing named test log or P5's ENDED mark stay open and are listed as blocked. Lead changes go to `handoff.md`.

## Technical Context

**Language/Version**: none (Markdown only; shell `sha256sum`, `git` and `grep` for receipts)
**Primary Dependencies**: lead's P5 protocol on main, the lead's driver and test files in `C:/GIT/MidiGenesis-tmp/`
(read only, hashed), CR-24 (steer.md at 93335f23b), steer.md 844e3741f §2 and §10
**Storage**: Markdown files in the repository
**Testing**: re-run of the receipt commands in quickstart.md gives the same hashes and counts
**Target Platform**: Windows, Git Bash
**Project Type**: research documentation
**Performance Goals**: n/a
**Constraints**: outcome-blind (no run folder, cells file, index, run-log result field, rulings-2026-12-10.md); no
holdout path; no builds, binaries, tokens, ctest or sends; no edit to lead-owned or frozen files; no commit (the research
lead commits)
**Scale/Scope**: one record file, one handoff note

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | No build or binary run. Pass |
| II Offline core | No provider call; no product change. Pass |
| V Evidence-backed delivery | Every verdict cites a path, commit or sha256. Pass |
| VI Honest claims | P5 labelled cost/process only; no outcome read; blocked items stated, not assumed. Pass |
| VII Provenance | Owner words quoted only as the lead's protocol quotes them, with that source. Pass |
| Workflow | Eight Spec Kit skills; research never implements product changes (handoff note instead). Pass |

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-204-p5-mg-1101-probe/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── handoff.md        # lead-owned changes research asks for (implement phase)
├── checklists/
└── tasks.md
```

### Deliverable

```text
docs/lab/research-review-audit/lanes/p5-check.md
```

**Structure Decision**: one research file beside the other lane review folders under `research-review-audit/`; the
lead's protocol stays in its single home and is cited, not copied.

## Complexity Tracking

None.
