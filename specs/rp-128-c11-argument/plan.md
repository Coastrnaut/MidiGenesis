# Implementation Plan: Argument node C11 (RP-128)

**Branch**: `research/paper` (Spec Kit dir `rp-128-c11-argument`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-128-c11-argument/spec.md`

## Summary

After RP-078..RP-081 are implemented and the lead says "proceed", write `docs/lab/paper/argument-nodes/C11.md`: one
six-field block in the `specs/rp-002-argument-nodes/contracts/argument-node.md` form — final wording (C11 as a
design rationale: a common task contract, per-provider and pinned-version capability checks, per-call cost records and
separated failure categories make local-versus-remote comparisons more interpretable), warrant in "claim, because
R1..R4" form, qualifiers (no study evaluates such a layer; fixed format is a treatment; budget differences documented
only; tokenizer-dependent usage; pinned versions; remote serving unverifiable from the client), the confound
counterargument (C11 entry of `counterarguments.md`) with scoped rebuttal and concessions, experiments (no X
experiment includes a provider; RQ11 blocked; X1 only as a precondition; P1a exploratory, unmatched) and edges (C10,
C04, C12, C20, C13) — at most 250 words in the field bodies, every statement traced. Research only; no native build.

## Technical Context

**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for word count and trace check
**Primary Dependencies**: `claim-evidence-matrix.csv` (counted C11 links), `lit/C11.json` (revised claim, reasons and
notes after RP-078..081), `counterarguments.md` (C11 entry), `experiments.md` (X1-X7, blocked arms, Section 4),
`argument-map.md` (provisional P5 edges, read only), `lit/C04.json`, `C10.json`, `C12.json`, `C13.json`, `C20.json`
(edge targets' current wording)
**Storage**: new file `docs/lab/paper/argument-nodes/C11.md` (directory created if missing)
**Testing**: 6 fields present; word count <= 250 (hard 275); trace table with 0 untraced statements; no
"local/remote is better" or "layer evaluated" wording; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (argument node)
**Performance Goals**: n/a
**Constraints**: no edit of `argument-map.md`; cite only matrix-counted links; no git writes; feature.json untouched
**Scale/Scope**: 1 node, 5 candidate edges

## Constitution Check

| Principle | Status |
|---|---|
| Honest claims | PASS: design rationale labelled; no provider experiment claimed; P1a not a comparison |
| Evidence-backed delivery | PASS: trace table in quickstart check |
| Offline / privacy | PASS: no network needed |
| No co-author attribution / no git writes | PASS |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-128-c11-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c11-node.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/argument-nodes/C11.md     (Phase B output)
```

**Structure Decision**: Reuse the umbrella argument-node contract; `contracts/c11-node.md` fixes the C11-specific
content constraints (design-rationale wording, experiments, edges).

## Complexity Tracking

None.
