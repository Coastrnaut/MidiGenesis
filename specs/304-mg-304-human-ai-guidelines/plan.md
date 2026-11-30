# Implementation Plan: MG-304 Human-AI guidelines

**Branch**: `worktree-agent-a942cfb8dfc64f914` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Research/design feature. Deliver `docs/round3/research/human-ai-guidelines.md`: a G1..G18 traceability matrix
(guideline, phase, MidiGenesis requirement, non-goal/adaptation, failure case, test, owning Round 3 features,
status, sources) plus method, limits, trade-offs and evidence status. Register verified sources S310..S312 in
`docs/research/sources.json` and `docs/research/source-register.md`. Extend `scripts/research_check.py` so Round 3
feature IDs (MG-302..MG-581) are valid `informs` targets and HCI categories exist, without touching Round 2
coverage rules. Add a shared standard-library checker `scripts/round3_research_check.py` with a per-feature profile
(MG-304 first; MG-305..MG-308 add profiles later) and a negative self-test, both in CTest.

## Technical Context

**Language/Version**: Python 3.10+ standard library (development tool, run with `-I`); Markdown documents; no C++ change.
**Primary Dependencies**: none new.
**Storage**: `docs/research/sources.json` (register), Markdown note under `docs/round3/research/`.
**Testing**: CTest `research.round3_mg304` (live repository), `research.round3_negative` (self-test on temp copies), existing `governance.research_register` (extended with Round 3 cases).
**Target Platform**: Windows x64 presets; checker is path-agnostic and offline.
**Project Type**: native desktop application; this feature is research documentation plus governance tooling.
**Performance Goals**: checker < 10 s.
**Constraints**: no network; paraphrase only; no PDFs; no user-profile paths; no observed-user-evidence wording; source IDs only in S310..S349.
**Scale/Scope**: 18 matrix rows, 3 sources.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: tests registered through CMake/CTest; Python is a development tool like other governance checks. |
| II Local-first, offline | Pass: checker offline; sources were fetched read-only during research, nothing downloaded into the repo. |
| III Modular engines | Pass: no product code change; mg_core untouched. |
| IV MIDI correctness | Not affected. |
| V Test-first evidence | Pass: negative self-test and live check written before the note; red log in `.autonomy/evidence/MG-304/`. |
| VI Honest claims | Pass: every row is "planned" or "partially present (baseline)" with a real path; checker rejects observed-user wording; verification levels state exactly what was read (ACM page refused automated access). |
| VII Provenance/license | Pass: paraphrased content, guideline titles only; no copied text or images. |
| Studio 2.0 human control | Pass: matrix requirements reinforce approval, locks, offline default and no invented progress. |

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/304-mg-304-human-ai-guidelines/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/round3-research-check.md
├── checklists/requirements.md, checklists/research-quality.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/round3/research/human-ai-guidelines.md     # deliverable
docs/research/sources.json                      # + S310..S312
docs/research/source-register.md                # + Round 3 section
scripts/research_check.py                       # Round 3 informs IDs + categories
scripts/round3_research_check.py                # new shared checker (profiles per feature)
tests/scripts/test_round3_research_check.py     # negative self-test
tests/scripts/test_research_check.py            # + Round 3 cases
tests/CMakeLists.txt                            # CTest registration
.autonomy/evidence/MG-304/                      # red/green logs
```

**Structure Decision**: one shared Round 3 research checker with per-feature profiles avoids five near-identical
scripts; each later research feature adds only its profile and CTest line.

## Complexity Tracking

None.
