# Build Requirements Quality Checklist: Deterministic brief paraphrase templates

**Purpose**: Validate that the paraphrase-set requirements are complete, clear and testable before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implemented.

## Requirement Completeness

- [x] CHK001 - Are the count (10 per brief, 240) and distinctness rules stated? [Completeness, Spec §FR-001, SC-001]
- [x] CHK002 - Is what each paraphrase record must carry (templates, classes, seed, targets) specified? [Completeness, Spec §FR-002, FR-003, contracts]
- [x] CHK003 - Are the used classes and the excluded classes with reasons required in one place? [Completeness, Spec §FR-005, FR-006]
- [x] CHK004 - Is the manifest content (per-file hashes, README hash, set hash) defined? [Completeness, Spec §FR-008, contracts]
- [x] CHK005 - Are the three named CTests and their self-tests required? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK006 - Is "no dropped or added constraint" defined as a checkable audit (canonical mention multisets)? [Clarity, Spec §FR-004, research D4]
- [x] CHK007 - Is "strictly meaning-preserving" pinned to a frozen list of four classes? [Clarity, research D1]
- [x] CHK008 - Is the seed family and per-brief seed rule defined? [Clarity, Spec §FR-002, research D3]
- [x] CHK009 - Is the number range for spelled numbers defined (up to two hundred)? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK010 - Do the scope's template forms and the typology rule agree (reorder excluded and listed, numeral spelling and filler tagged)? [Consistency, plan Known issues, Spec §FR-006]
- [x] CHK011 - Is the Python placement consistent with the owner rule and the prompt (scripts/experiments, `python -I`, existing file)? [Consistency, Spec §Assumptions, plan Constitution Check]
- [x] CHK012 - Are the test names identical across spec, contract and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Is every success criterion countable (240, 100 %, 3 tests)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Is each detectable failure (changed target, untagged template, regeneration differs) tied to a test? [Measurability, Spec §US1, US2, FR-011]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the too-few-templates case defined (fail loudly, never fewer than 10)? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are unstated targets and approximate or inferable wording protected from rewrites? [Edge Case, Spec §Edge Cases]

## Dependencies, Boundaries and Non-functional

- [x] CHK017 - Is the parser-independence boundary (no src/ai or parser source read) stated? [Boundary, Spec §FR-007]
- [x] CHK018 - Are offline-only and 0 USD stated? [Non-functional, Spec §FR-010]
- [x] CHK019 - Are the inputs (R6-004 briefs and sidecars, MG-659) and the first consumer (MG-716) named? [Dependency, Spec §Input]
- [x] CHK020 - Is the evidence named (CTest names, manifest path)? [Traceability, Spec §FR-008, FR-011]

## Notes

- Reviewed 2026-12-05 against spec.md, plan.md, research.md, data-model.md and contracts/paraphrase-set.md; all items
  met without spec changes.
