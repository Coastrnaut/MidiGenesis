# Requirements Quality Checklist: MG Chart format preview

**Purpose**: Unit tests for the requirements of MG-3594 (safety, equality proof, dialects, F1 seam, surface parity)
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that code exists.

## Safety (no silent rewrite, no write)

- [x] CHK001 Is "never writes" stated for every surface (core, CLI, MCP), including workspace versions? [Completeness, Spec §FR-002, §FR-010]
- [x] CHK002 Does the spec name the paths that must not format text (import, save, check, send)? [Coverage, Spec §FR-001]
- [x] CHK003 Is it specified which bytes may change (inside statement spans only) and which never change (comments, fences, blank lines, line endings, header title)? [Clarity, Spec §FR-007]
- [x] CHK004 Is the boundary between an applied change and a proposal decided by an objective test rather than judgement? [Measurability, Spec §FR-005, §FR-006]

## Equality and proof

- [x] CHK005 Are all fields of design v2 equality enumerated, including lane order with empty lanes and event IDs? [Completeness, Spec §FR-005]
- [x] CHK006 Is idempotence required and measurable? [Measurability, Spec §FR-007, §SC-002]
- [x] CHK007 Do the corpus success criteria keep charts that do not build visible in the denominator? [Coverage, Spec §SC-001]
- [x] CHK008 Is a time target given for one preview so the proof cost is bounded? [Gap, Non-Functional]

## Rules and dialects

- [x] CHK009 Are the version-1 rules listed exhaustively with versioned names? [Completeness, Spec §FR-004]
- [x] CHK010 Is each rule's canonical form (old shape to new shape) defined? [Clarity, Gap]
- [x] CHK011 Is it stated that funk rules never apply to industrial charts, and that the industrial `PART` form is left as it is? [Consistency, Spec §FR-008, Gap]
- [x] CHK012 Is dialect mismatch handled without guessing or switching dialect? [Edge Case, Spec §US3]

## F1 seam

- [x] CHK013 Is the reuse of F1 limited to code, severity, phase and the blocking answer, with nothing redefined? [Consistency, Spec §FR-009]
- [x] CHK014 Is the dependency on MG-3593 and the waiting rule documented? [Dependency, Spec §Assumptions]
- [x] CHK015 Are F5's own refusal codes complete and identical in spec and contract? [Consistency, Spec §Edge Cases, contracts/format-preview.md]

## Surfaces

- [x] CHK016 Are the inputs of each surface defined, with the no-path rule for MCP? [Completeness, Spec §FR-010]
- [x] CHK017 Is surface parity measurable (byte-identical output)? [Measurability, Spec §SC-005]
- [x] CHK018 Is the composer role registration decision unambiguous under the 16-tool cap? [Clarity, Spec §Assumptions]
- [x] CHK019 Are offline, no-provider and Qt-free requirements stated? [Completeness, Spec §FR-011]

## Review notes (2026-12-14)

- Fixed before ticking: CHK003 (FR-007 now limits changes to statement spans and names the bytes that never change),
  CHK007 (SC-001 reports refused charts per dialect), CHK008 (new SC-006, under 1 s per chart, measured), CHK010
  (FR-004 rule table with old and new shapes), CHK011 (FR-004: funk rules only in the funk dialect; `PART` left as
  written).
- CHK018: the role entry is conditional on F1's binding leaving room under the 16-tool cap, with a named fallback (the
  role-swap change); judged unambiguous.
