# Implementation Plan: Argument node C01 (RP-118)

**Branch**: `research/paper` (Spec Kit dir `rp-118-c01-argument`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-118-c01-argument/spec.md`

## Summary

After RP-038..RP-041 are implemented and the lead says "proceed", write `docs/lab/paper/argument-nodes/C01.md`: one
six-field block in the `specs/rp-002-argument-nodes/contracts/argument-node.md` form — final wording (one claim,
primary adherence clause plus secondary repeatability/locality clause), warrant in "claim, because R1..R4" form,
qualifiers, the domain-training counterargument (C01 entry of `counterarguments.md`) with scoped rebuttal and
concessions, experiments (X1 for, X2 tie/limit, X3-X7 not bearing), and edges (C15-C18, C20, C02, C03, C07) —
at most 250 words in the field bodies, every statement traced. Research only; no native build.

## Technical Context

**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for word count and trace check
**Primary Dependencies**: `claim-evidence-matrix.csv` (counted C01 links), `lit/C01.json` (revised claim and reasons
after RP-038..041), `counterarguments.md` (C01 entry), `experiments.md` (X1-X7), `argument-map.md` (provisional
edges, read only), `lit/C02,C03,C07,C08,C15,C16,C17,C18,C20.json` (edge targets' current wording)
**Storage**: new file `docs/lab/paper/argument-nodes/C01.md` (directory created if missing)
**Testing**: 6 fields present; word count <= 250 (hard 275); trace table (statement → source) with 0 untraced; no
quality claim; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (argument node)
**Performance Goals**: n/a
**Constraints**: no edit of `argument-map.md`; cite only matrix-counted links; no git writes; feature.json untouched
**Scale/Scope**: 1 node, ~9 edges considered

## Constitution Check

| Principle | Status |
|---|---|
| Honest claims | PASS: X2 ceiling and absent LLM path stated; no better-music claim; repo experiments not literature |
| Evidence-backed delivery | PASS: trace table in quickstart check |
| Offline / privacy | PASS: no network needed |
| No co-author attribution / no git writes | PASS |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-118-c01-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c01-node.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/argument-nodes/C01.md     (Phase B output)
```

**Structure Decision**: Reuse the umbrella argument-node contract; `contracts/c01-node.md` fixes the C01-specific
content constraints (clauses, experiments, edges).

## Complexity Tracking

None.
