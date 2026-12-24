# Specification Quality Checklist: A finished song names the marks that had no effect

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:46-51: the warning is gone by the time the song is filed.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The three stories (spec.md:44-104) are in the words of a person who runs a batch.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Every story has its reason, test and scenarios; all sections are filled (spec.md:42-181).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [ ] Requirements are testable and unambiguous
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:160-169, all counts.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:160-169 speaks of songs, records, fields and events.
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:117-118 and 181 (notes are out), 37-40.
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:173-181.

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Seeing the remark, no effect on the song, songs without one (spec.md:44-104).
- [ ] Feature meets measurable outcomes defined in Success Criteria
- [ ] No implementation details leak into specification

## Notes

- Boxes are left open for the reader (agent rule: never tick by script). Self-review: no NEEDS CLARIFICATION
  markers; product-facing names (codes, record.json, events.jsonl) are not implementation details under CLAUDE.md;
  open points for clarify: where the run's summary lives, the not_carried count unit, the schema version.
