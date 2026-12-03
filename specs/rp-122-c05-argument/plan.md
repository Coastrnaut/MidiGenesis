# Implementation Plan: Argument node C05 (executable musical tools)

**Branch**: `research/paper` (Spec Kit dir `rp-122-c05-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-122-c05-argument/spec.md`

## Summary

After RP-054..RP-057 are implemented, write `docs/lab/paper/argument-nodes/C05.md` in the umbrella block format
(`specs/rp-002-argument-nodes/contracts/argument-node.md`): final wording (no stronger than the revised claim), a
warrant joining R1-R4, qualifiers, the strongest counterargument chosen by the defeat-count rule with a response, X4 and
the blocked RQ05 arm as the bearing experiments, and the edges C05 → C07 and C05 → C13 (depends on). About 250 words or
fewer. The lead merges it into `argument-map.md` and runs the adversarial check.

## Technical Context

**Language/Version**: Markdown; Python 3 (stdlib, `-I`) only for a word count

**Primary Dependencies**: inputs `lit/C05.json`, `claim-evidence-matrix.csv` (C05 rows), `counterarguments.md` §C05,
`experiments.md` (X4, §4 exploratory, §1 blocked arms), `preregistration.json` (RQ05 blocked), `argument-map.md`

**Storage**: one new file `docs/lab/paper/argument-nodes/C05.md` (creates the directory)

**Testing**: six-field presence; word count <= ~250 (hard 275); each sentence mapped to a source in a trace table kept in
the scratch folder; no quality or listening claim

**Target Platform**: shared checkout, no git writes by the worker

**Project Type**: research documentation package

**Performance Goals**: N/A

**Constraints**: written only after the four evidence features are implemented; unreviewed links marked "(pending
re-review)"; `argument-map.md` not edited

**Scale/Scope**: 1 node, about 250 words

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| V Evidence-backed delivery | PASS (adapted): every statement traced to a matrix row, register entry or X result |
| VI Honest claims | PASS: no better-music claim; X4 limits stated; RQ05 blocked stated; P1a non-confirmatory |
| II/VII privacy, provenance | PASS: no outbound calls needed; no new sources |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-122-c05-argument/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/c05-node.md
├── checklists/
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/argument-nodes/C05.md   new node file (only write)
```

**Structure Decision**: one file per node so the lead can merge nodes into `argument-map.md` without conflicts.

## Complexity Tracking

None.
