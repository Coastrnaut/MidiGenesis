# Specification Quality Checklist: When two hits of one drum meet on a step, the louder one stays

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Internal names stand only in the quoted ledger text (spec.md:9-13), not in a requirement.
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:51-52: an accent the writer asked for is lost in 10 finished songs.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The stories (spec.md:45-109) speak of rows, hits, loud and soft.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Every story has its reason, test and scenarios; all sections are filled (spec.md:43-189).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 to FR-010 each fix one result; ties, TAKE, several hits and the place are decided at spec.md:31-41 and 113-119.
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:170-179.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SEEDs, hits, steps, hashes and versions only (spec.md:170-179).
- [ ] All acceptance scenarios are defined -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001's refusal of another word and FR-010's joining had no scenario; US1 scenarios 7 and 8 added; open for a second look
- [x] Edge cases are identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:111-126, 11 cases.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:118-119 (near hits), 126 (metal lanes), 187 (the locked reading).
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:181-189.

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-010 had no scenario or criterion; scenario 8 and SC-008 added (lead); open for a second look
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The louder hit stays, old charts stay, the note (spec.md:45-109).
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): after gate 2; no core.chart_louder_hit_*, core.chart_rules_versions_* or cli.chart_louder_hit test in gate 1's log
- [x] No implementation details leak into specification -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): As the first box.

## Notes

- The boxes stay open for a reader who did not write the spec (the lead, 2026-12-23). Research's ruling (3c17bc53e8) answered the three
  points that were open here: the remark is a note that the CHART never reads, the setting is a header line of its own, and a TAKE
  note always stays.
