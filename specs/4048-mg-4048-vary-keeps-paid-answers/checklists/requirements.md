# Specification Quality Checklist: 'Vary with AI' keeps every answer that was already paid for

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Focused on user value and business needs (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Written for non-technical stakeholders (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] All mandatory sections completed (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Requirements are testable and unambiguous (wrong, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd): FR-003 against the code for a local refusal; FR-003 repaired as the reader wrote, open until a reader has seen the new text) -> wrong again, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 21: FR-004 promises "how many of how many" for every early end, but a store failure (FR-005, the new edge case) shows only the store error; repair needs a new id for the known gap - lead (FR-004 repaired as reader EE wrote ("except when storing fails (FR-005)", MG-4400 for the gap); open until a reader has seen it) -> second look, reader GG A1 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: the exception right; one more case wrong (nothing stored, contextual_actions.cpp:506); GG's sentence added to FR-004; open for a further look (right on the look at the applied correction, reader GG at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md)
- [x] Success criteria are measurable (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Success criteria are technology-agnostic (no implementation details) (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] All acceptance scenarios are defined (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Edge cases are identified (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Scope is clearly bounded (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Dependencies and assumptions identified (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (wrong, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd): the verb route had no requirement; FR-009 and SC-005 added as the reader wrote, open until a reader has seen them) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 21 (reader EE at 4af90482cd): FR-009 has SC-005; every other FR its story or SC
- [x] User scenarios cover primary flows (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))
- [x] Feature meets measurable outcomes defined in Success Criteria (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd)) -> the changed test expectation ("nothing is resent", test_mg4048_verb_reply_refused.cpp:246) judged right against FR-006, reader GG item 3 of the test expectations
- [x] No implementation details leak into specification (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at f63fba4fdd))

## Notes

- The record event name (`context.result`) and the codes (`ctx.reply_malformed`) are product-facing names (diagnostic
  codes and stored records), not implementation details.
- Validation pass 1: all items pass.
