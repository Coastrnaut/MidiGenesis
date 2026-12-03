# Implementation Plan: Argument node C20 (reproducible research instrument, deterministic offline path)

**Branch**: `research/paper` (Spec Kit dir `rp-137-c20-argument`; ledger RP-137) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-137-c20-argument/spec.md`

## Summary

After RP-114..RP-117 are implemented, write `docs/lab/paper/argument-nodes/C20.md`: a six-field block (final wording,
warrant "C20, because R1-R4", qualifiers, strongest counterargument with concession and residual rebuttal,
experiments, edges) of at most 275 words, in the existing node style. The wording limits reproducibility to the
deterministic offline path and drops "hybrid" as a reproducibility claim. Experiments: X1 (scope stated), X7 as an R3
instance, X5's correction as an R4 instance, deviations 8 and 9 conceded. Edges agree with the existing C01, C03, C07,
C08, C09, C11 and C19 nodes or are flagged. Every statement is traced in `trace.md`, together with the RP-157 answer
table; while RP-157 is pending the node says so and the feature ends "implemented, blocked on RP-157".

## Technical Context

**Language/Version**: none to build; Markdown; a Python 3 stdlib word counter (`python -I`) in the scratch directory.

**Primary Dependencies**: inputs only: `claim-evidence-matrix.csv` (snapshot at Phase B start), `lit/C20.json` after
RP-114..RP-117, `counterarguments.md` C20, `experiments.md` (X1, X5, X7), `deviations.md` (items 8, 9),
`argument-nodes/C01..C19.md`, `lit/redteam-C20.json` (if present).

**Storage**: new `docs/lab/paper/argument-nodes/C20.md`; `specs/rp-137-c20-argument/trace.md`.

**Testing**: six fields present; word count of the six fields at most 275; every sentence has a trace row; edges each
carry status; no edit to `argument-map.md`; governance/docs ctest subset unaffected.

**Target Platform**: shared checkout `C:/GIT/MidiGenesis`.

**Project Type**: research argument record.

**Performance Goals**: no network calls.

**Constraints**: no git writes; no MG IDs; no product files; written only after the evidence features; merged but
unreviewed links only as "provisional"; `.specify/feature.json` persist skipped.

**Scale/Scope**: 1 node, about 250 words; 6-8 edges; 0 to N red-team findings.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: research-only |
| II Offline core / VII privacy | PASS: no network |
| V Evidence-backed delivery | PASS (adapted): every statement traced to a counted link, register entry, red-team finding or X result |
| VI Honest claims | PASS: LLM outputs excluded from reproducibility; one-machine scope of X1 and own trail gaps conceded |
| VII License/provenance | PASS: no third-party text beyond short quotes |
| Research lead boundary | PASS: no product files |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-137-c20-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c20-node.md
├── checklists/requirements.md, checklists/argument.md
├── trace.md             (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/argument-nodes/C20.md     new node (the only repository write)
```

**Structure Decision**: node format of `argument-nodes/C09.md` and the parent contract in
`specs/rp-002-argument-nodes`.

## Complexity Tracking

None.
