# Implementation Plan: Theory definitions research input for MG-725 (RP-183)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-183-theory-definitions-input/spec.md`

## Summary

Write three research documents under `docs/lab/eng-support/theory-definitions/` that MG-725's engineering agent reads
before writing its frozen definitions spec: `definitions.md` (10 entries: 9 rules plus key finding; operational
definitions, sources with locators and access status, disagreements with recommendations, worked examples, the seven
hard negatives, profile values with provenance, a proposed located-finding JSON shape), `fixture-cases.md` (constructed
cases per rule and per key class with construction parameters and labels) and `README.md` (status, use, limitations,
sources table). Sources were checked in Phase 0 (see research.md); the documents are written from those notes only.

## Technical Context

**Language/Version**: Markdown documents; JSON examples inside them. No product code.
**Primary Dependencies**: none. Helper check (JSON examples parse; quote length) is a throwaway script in the gitignored
`out/rp183/`, run with `python -I`.
**Storage**: files in the repository.
**Testing**: `out/rp183/check_docs.py` (JSON blocks parse, every rule heading has Source/Disagreements/Example
sections, the seven hard-negative labels are present, no forbidden words); `ctest --preset windows-msvc-release -R
"^(governance|docs)\."` is not required because no governed file changes, but `git diff --stat` must show only the
two allowed folders.
**Target Platform**: readers are engineering agents (MG-725, MG-728, MG-736, MG-742, MG-753).
**Project Type**: research documentation (doc-only, no native build).
**Performance Goals**: n/a.
**Constraints**: open access only; under 60 OpenAlex calls (4 used); quotes 15 words or fewer; no copied music; no
values from memory; no edits outside the two allowed folders.
**Scale/Scope**: 10 entries, 7 hard negatives, 6 key classes plus contradiction cases.

## Constitution Check

- I Native Windows toolchain: not affected (no build change). PASS
- II Local-first offline core: not affected; source checks were research-side reads of open pages, no product
  connection. PASS
- III Modular engines: not affected. PASS
- IV Verified MIDI correctness: fixture proposals use MIDI note numbers and bar/beat positions consistent with SMF
  semantics; engineering generates and verifies. PASS
- V Test-first evidence: the document check runs before the feature is marked done; engineering's tests are named in
  MG-725 and untouched. PASS
- VI Honest, measurable quality: unverifiable values marked GAP; access status per source. PASS
- VII Provenance, privacy, license: sources table with licences; short quotes only; no copied music; the OpenAlex key
  is never printed or committed. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-183-theory-definitions-input/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/finding-shape.md
├── checklists/
├── tasks.md
└── status.md
```

### Deliverables (repository root)

```text
docs/lab/eng-support/theory-definitions/
├── README.md          # status, use, limitations, sources table
├── definitions.md     # 10 entries + hard negatives + finding shape (proposal)
└── fixture-cases.md   # constructed cases per rule and per key class
```

**Structure Decision**: one folder under `docs/lab/eng-support/` (research-owned support for engineering, the same
place as earlier support notes); nothing under `docs/lab/engineering/`.

## Complexity Tracking

None.
