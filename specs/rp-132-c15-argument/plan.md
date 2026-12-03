# Implementation Plan: Argument node C15 (RP-132)

**Branch**: `research/paper` (Spec Kit dir `rp-132-c15-argument`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-132-c15-argument/spec.md`

## Summary

After RP-094..RP-097 are implemented and the lead says "proceed", write the C15 claim node to
`docs/lab/paper/argument-nodes/C15.md`: final wording no stronger than the revised claim (measures made controllable
and checkable; ranges make separation and crossing checkable), a "claim, because R1-R4" warrant, qualifiers, the
circularity counterargument with concession and scope rebuttal, X6 as the one bearing experiment (construct checks),
X7 touching, X1-X5 not bearing, and edges (depends on C01 and C03; qualified by C13; C17 and C14 checked). Every
statement is traced to a counted link, the counterargument register or an experiment result; the trace table stays
in this feature directory. Research only; no native build.

## Technical Context

**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for word count and the trace check
**Primary Dependencies**: `claim-evidence-matrix.csv` (counted C15 links), `lit/C15.json` (revised claim, reasons,
argument notes after RP-094..097), `counterarguments.md` (C15 entry), `experiments.md` (X1-X7), `argument-map.md`
(provisional P1 → P2 edge; read only), nodes `argument-nodes/C01.md` and `C03.md` (edge consistency), `lit/C13.json`,
`lit/C14.json`, `lit/C17.json` (edge targets' current text)
**Storage**: `docs/lab/paper/argument-nodes/C15.md` (only file written outside this directory);
`specs/rp-132-c15-argument/trace.md` (audit trace table)
**Testing**: six fields present; field-body word count <= 250 (hard 275); trace table has one row per factual
statement with source; no uncounted link used as support; no quality wording ("better music", "higher quality")
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (argument node)
**Performance Goals**: n/a
**Constraints**: no writes to `argument-map.md`, `.specify/feature.json` or git; node written only after "proceed"
and after RP-094..RP-097 are implemented; quotes < 15 words
**Scale/Scope**: 1 node, 6 fields, about 4-5 edges

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no network use; no product change |
| Evidence-backed delivery | PASS: every statement traced to counted links, register entry or experiment result |
| Honest claims | PASS: no quality or listening claim; X6 stated as construct check; merged links only "pending" |
| License / provenance | PASS: own wording; no copied text beyond short quotes |
| No co-author attribution / no git writes | PASS: lead commits and merges into `argument-map.md` |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-132-c15-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c15-node.md
├── checklists/requirements.md  checklists/argument.md
├── trace.md            (Phase B, audit trace table)
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/argument-nodes/C15.md     new node file (six fields + Open items + Check)
```

**Structure Decision**: Reuse the umbrella node form (`specs/rp-002-argument-nodes/contracts/argument-node.md`) and
the C01/C03 node layout; add a C15-specific contract.

## Complexity Tracking

None.
