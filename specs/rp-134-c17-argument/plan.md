# Implementation Plan: Argument node C17 (RP-134)

**Branch**: `research/paper` (Spec Kit dir `rp-134-c17-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-134-c17-argument/spec.md`

## Summary
After RP-102..RP-105 are implemented, write `docs/lab/paper/argument-nodes/C17.md`: six fields (final wording,
warrant, qualifiers, strongest counterargument with concession/rebuttal, experiments X1-X7, edges), about 250 words
(hard limit 275), plus an "Open items" block outside the fields. Every statement traced to `lit/C17.json`,
`counterarguments.md` or `experiments.md`; the self-audit trace table stays in this feature directory. Reuses the
definitions and contract of `specs/rp-002-argument-nodes`.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for the word count and trace checks
**Primary Dependencies**: `docs/lab/paper/evidence/literature/C17.json` (after RP-105), `claim-evidence-matrix.csv` (counted links),
`counterarguments.md` (C17 section), `experiments.md` (X1-X7), `argument-map.md` (pillars, dependencies, read only),
`argument-nodes/C01.md` (format precedent)
**Storage**: new file `docs/lab/paper/argument-nodes/C17.md`; trace table `specs/rp-134-c17-argument/trace.md`
**Testing**: [contracts/node.md](contracts/node.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper, Windows; owner rule 2026-12-03); PDF cache stays in the shared `C:/GIT/MidiGenesis/docs/pdf/`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a
**Constraints**: no network needed; no edits to `argument-map.md`, `lit/*` or the ledger; no git writes; no
`.specify/feature.json`; statements on merged links marked "(pending re-review)" and never resting on them alone
**Scale/Scope**: one node, about 250 words, 4 reasons, 7 experiments screened, about 6 edges

## Constitution Check
| Principle | Status |
|---|---|
| V Evidence-backed delivery | PASS (adapted): every statement traced (trace.md) |
| VI Honest claims | PASS: no quality, preference or measured brief-adherence claim; repository experiments not presented as literature; brief adherence stated as untested |
| VII License/provenance | PASS: no quotes beyond 15 words; no copied music |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-134-c17-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node.md
├── checklists/requirements.md  checklists/argument.md
├── trace.md            (Phase B: statement → source table)
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/argument-nodes/C17.md     new node (the lead merges it into argument-map.md)
```
**Structure Decision**: single new node file; nothing else outside this feature directory.

## Complexity Tracking
None.
