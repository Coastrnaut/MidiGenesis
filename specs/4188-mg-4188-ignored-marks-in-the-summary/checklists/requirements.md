# Specification Quality Checklist: A finished song names the marks that had no effect

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): checkRecord (spec.md:94) and factory_run.cpp (174) named; replaced by "the check of a record" and the item ended after "the starting point"; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): checkRecord and factory_run.cpp are gone. post.json, record.json and events.jsonl are files of the song's record that a person reads; one test name stands in a clarification.
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:46-51: the warning is gone by the time the song is filed.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The three stories (spec.md:44-104) are in the words of a person who runs a batch.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Every story has its reason, test and scenarios; all sections are filled (spec.md:42-181).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 "finished" against the clarification and tasks.md:33; repaired as CHK017; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 fits the clarification, US2-3 and tasks.md:33 (T014). FR-002 defines what is counted for each code, FR-004 where it is written, FR-001 the five codes; the first Input's other codes are taken back by the clarification :37-40.
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:160-169, all counts.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:160-169 speaks of songs, records, fields and events.
- [x] All acceptance scenarios are defined -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): a held song with a remark and a rebuild that replaces or clears the entries had no scenario; US2 scenarios 3 and 4 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US2-3 (held song) and US2-4 (rebuild without the mark) are there; FR-002's \"replaces\" is stated in the edge case :118-119.
- [x] Edge cases are identified -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): factory reprove of a song filed before this feature was missing (factory_post.cpp:603, tasks.md:56); edge case added: /3 to /9 proved again without entries (lead); also the summary names late_at and louder_hit_lost as not covered (lead); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :123 proving again under /3 to /9, :124-125 the two codes that are not covered; refused, joined and rebuilt songs and several lines were there before.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:117-118 and 181 (notes are out), 37-40.
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:173-181.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-008 had no criterion; SC-001 now says no entry holds more than code, lines, count and unit; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-008 is in SC-001 (\"no entry holds more than code, lines, count and unit\"); FR-003/009 US1-1, SC-001; FR-005 SC-003; FR-006 SC-004; FR-007 US3-2, SC-005.
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Seeing the remark, no effect on the song, songs without one (spec.md:44-104).
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): after gate 2; no core.factory_marks_* or cli.factory_marks* test in gate 1's log (reader tick01, 2026-12-24: right)
- [x] No implementation details leak into specification -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): as the first box; repaired; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; I searched spec.md for source names and found none.

## Notes

- Boxes are left open for the reader (agent rule: never tick by script). Self-review: no NEEDS CLARIFICATION
  markers; product-facing names (codes, record.json, events.jsonl) are not implementation details under CLAUDE.md;
  open points for clarify: where the run's summary lives, the not_carried count unit, the schema version.
