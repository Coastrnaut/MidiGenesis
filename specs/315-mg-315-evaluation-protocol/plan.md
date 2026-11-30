# Implementation Plan: MG-315 Evaluation protocol

**Branch**: `315-mg-315-evaluation-protocol` (worktree branch) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Write the Round 3 evaluation protocol (`docs/round3/evaluation/protocol.md`): owner walkthrough scripts W1..W8,
a blank record form, evidence classes, an optional consent-first human session plan, accessibility checks
(keyboard, focus, Narrator, contrast; WCAG 2.2 S410, Narrator guide S411), local-only instrumentation and an owner
decision table. A standard-library checker (`scripts/evaluation_protocol_check.py`) validates the protocol and any
filled records in `docs/round3/evaluation/records/`, rejecting participant-research wording outside the
`## Forbidden wording` section, incomplete performed records, participant sessions without consent IDs and
personal identifiers. A self-test (`tests/scripts/test_evaluation_protocol_check.py`) plants each defect in temp
copies. Both are registered in CTest (`governance.evaluation_protocol`, `governance.evaluation_protocol_negative`).
A research note `docs/round3/research/evaluation-protocol.md` records sources S410..S413.

## Technical Context

**Language/Version**: Python 3.10+ standard library (dev tool, run with `-I`); Markdown docs. No C++ change.
**Primary Dependencies**: none new; reads `docs/research/sources.json`.
**Storage**: Markdown files in the repository only.
**Testing**: CTest `governance.evaluation_protocol` (live repo) and `governance.evaluation_protocol_negative` (temp trees).
**Target Platform**: Windows x64 build tree; checker path-agnostic (`--root`).
**Project Type**: native desktop app; this feature is docs + governance tooling.
**Performance Goals**: checker < 2 s.
**Constraints**: offline, no subprocess in checker, no user-profile paths, no personal data, repository wording policy respected.
**Scale/Scope**: 1 protocol, 0..n records, 4 sources.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: test registered via existing CMake/CTest Python pattern. |
| II Local-first, offline | Pass: checker offline; instrumentation defined as local-only, opt-in. |
| III Modular, safe integrations | Pass: no product code; no telemetry introduced. |
| IV MIDI correctness | Not affected. |
| V Test-first evidence | Pass: self-test first, red log in `.autonomy/evidence/MG-315/`. |
| VI Honest claims | Pass: core purpose; all results `pending`, owner walkthrough never labelled participant research. |
| VII Provenance/privacy | Pass: sources paraphrased; records hold role/pseudonym only. |
| Studio 2.0 human control | Pass: "human judgments separate from automation" is exactly the evidence-class rule. |

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/315-mg-315-evaluation-protocol/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/evaluation-protocol-check.md
└── checklists/requirements.md, checklists/evidence-integrity.md
```

### Source Code (repository root)

```text
docs/round3/evaluation/protocol.md          # the protocol
docs/round3/evaluation/records/README.md    # where filled records go (none committed)
docs/round3/research/evaluation-protocol.md # research note, S410..S413
docs/research/sources.json, source-register.md
scripts/evaluation_protocol_check.py
tests/scripts/test_evaluation_protocol_check.py
tests/CMakeLists.txt                        # two add_test lines
scripts/research_check.py                   # accept Round 3 informs IDs (same hunk as the MG-304 branch)
```

**Structure Decision**: follow existing governance-check pattern (`scripts/*_check.py` + `tests/scripts/test_*.py`).

## Complexity Tracking

No violations.
