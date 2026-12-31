# Sending Requirements Checklist: MG-4619 cut-off or empty Claude Code reply

**Purpose**: Unit tests for the requirements: cut-off and empty reply handling, no resend or silent switch, privacy, owner
texts, plants and test names
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement quality criterion met, not that code is done.
Boxes are left open on the lead's instruction until the review.

## Requirement Completeness

- [x] CHK001 Is the handling of each way a reply can end (end_turn, max_tokens, context window, not reported, unknown value, empty) specified for every caller in R174? [Completeness, Spec §FR-001..FR-011, contracts/cli-cut-off.md] (reader R4619, 2026-12-24: right after fixes: the empty max_tokens reply and the tool loop's final turn were missing; "none needed" rows are regressions, research.md)
- [x] CHK002 Is "not reported" defined, and is it kept separate from a reported but unknown stop reason? [Clarity, Spec §FR-001, plan "Design by FR"] (reader R4619, 2026-12-24: right; plan and data-model.md: raw "" vs `Unknown`)
- [x] CHK003 Are the Proof E writer's refusal outcome, code, message and the state of the draft branch all specified? [Completeness, Spec §FR-007] (reader R4619, 2026-12-24: right; FR-007 and US1 scenario 1; the check sits before the commit, sentence_song.cpp:262-271)
- [x] CHK004 Is the exact condition for "the song is cut off" stated, and kept apart from ordinary reader errors that still go to repair? [Clarity, Spec §Clarifications Q1, §FR-007] (reader R4619, 2026-12-24: right; `!doc.finished || !doc.fatal.empty()`, verb_reply.cpp:135-140, 623)
- [x] CHK005 Is the repair "shorter block" rule measurable (unit, compared against what, and when it applies)? [Measurability, Spec §FR-008, §Clarifications Q4] (reader R4619, 2026-12-24: right after a fix: the sent block holds the error being repaired (`M A4 4 Q4 4 r 8`, write_industrial_error.txt:22), so FR-008 now says a refused pitch still counts its written length)
- [x] CHK006 Are the new call-record keys, their values when nothing is reported, and the schema-version decision documented? [Completeness, Spec §FR-006, data-model.md] (reader R4619, 2026-12-24: right; keys added to studioCliCallRecord, cli_studio_route.cpp:848-878, schema stays /1)
- [x] CHK007 Are the new fixtures (`max_tokens.jsonl`, `empty_result.jsonl`) and their synthetic origin specified? [Completeness, Spec §Key Entities, research.md D10] (reader R4619, 2026-12-24: right after a fix: they are now copies of success.jsonl with the placeholder kept, so the test_verb_reply_kept `Cli` helper can use them, and `no_stop_success.jsonl` replaces an unused fixture)

## Requirement Consistency

- [x] CHK008 Is the CLI route's cut-off rule consistent with the API route's `route.api.reply_cut_off` (same sentence, refusal, never applied)? [Consistency, Spec §FR-004] (reader R4619, 2026-12-24: right; T1 equals api_verb_route.cpp:361 word for word; the CLI route also refuses a context stop, research.md D4)
- [x] CHK009 Is the departure from the ledger acceptance ("same normalizeResponse") stated with its reason and the follow-up wording note? [Conflict, Spec §Assumptions, §Clarifications Q2] (reader R4619, 2026-12-24: right; resilience.cpp:177-195 fails context and empty max_tokens replies, which factory_run.cpp:276-277 holds; wording note is T031)
- [x] CHK010 Are the departures from R174 row 1 (narrowed writer refusal) and from the empty-reply code naming recorded? [Consistency, research.md "R174 rows folded in"] (reader R4619, 2026-12-24: right; the further departure, an empty max_tokens reply staying ok at the provider, is recorded in research.md "Effect of FR-002")
- [x] CHK011 Do the factory rules for max_tokens (held) and the verb rule (refused) stay deliberately different, and is that stated? [Consistency, Spec §Edge Cases] (reader R4619, 2026-12-24: right; before the FR-002 fix the empty max_tokens case broke this, test_factory_cli_route.cpp:305-310)

## No resend, no silent switch

- [x] CHK012 Is it stated that no refusal or failure in this feature leads to an automatic resend? [Completeness, Spec §FR-012] (reader R4619, 2026-12-24: right)
- [x] CHK013 Is it stated that no outcome switches to another provider or route, including the API route? [Completeness, Spec §FR-012] (reader R4619, 2026-12-24: right; FR-012 and the constitution row III)
- [x] CHK014 Is the number of sends after a refused Proof E write measurable? [Measurability, Spec §SC-002] (reader R4619, 2026-12-24: right; `run.sends` in the core test and `programStarts()` over the fake CLI, now in test_verb_reply_kept)

## Privacy and storage

- [x] CHK015 Is it specified that no new copy of reply text is stored, and that the existing reply file is the only stored text? [Completeness, Spec §FR-013] (reader R4619, 2026-12-24: right after a fix: a failed send already keeps a stream file too (keepCliReplyAndStream, cli_studio_route.cpp:99-108), and FR-002 makes the empty reply such a failure; FR-013 now names that existing file)
- [x] CHK016 Is the treatment of raw transcripts (opt-in, unchanged) stated? [Clarity, Spec §FR-013] (reader R4619, 2026-12-24: right)

## Owner texts

- [x] CHK017 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: spec:209-214 lists T1 to T6, each with its FR and its mark; the box asks for the list, not for the owner's yes) Is every new or changed user-visible sentence listed with its FR and marked "waits for the owner's yes"? [Completeness, Spec §Owner texts] (reader R4619, 2026-12-24: open, waits for the owner's text; T1-T6 are listed and marked, each tied to its FR)
- [x] CHK018 Is it stated that no text sent to the AI changes? [Completeness, Spec §Functional Requirements] (reader R4619, 2026-12-24: right)
- [x] CHK019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: spec:209-214) Is the reused API sentence (T1) marked, even though it is not new wording? [Consistency, Spec §FR-004] (reader R4619, 2026-12-24: open, waits for the owner's text; T1 is marked in FR-004 and the Owner texts list)

## Plants and test names

- [x] CHK020 Does every FR name a plant and the test that goes red? [Traceability, Spec §FR-001..FR-013, quickstart.md] (reader R4619, 2026-12-24: right after fixes: P8's cut was a no-op (repair_industrial.txt has one row), P12 named a test file with no fake CLI, P4 and P13 needed the asserts that make them red; P11b added)
- [x] CHK021 Does a plant cover the missing-stop-reason case? [Coverage, Spec §FR-001 P1, §FR-007 P7] (reader R4619, 2026-12-24: right; P1, P7, P8, P9, P10, P11, P11b)
- [x] CHK022 Is each named test file real in the code copy, and does each new test name say what it proves? [Clarity, plan Technical Context] (reader R4619, 2026-12-24: right; all named files exist, ctest names follow the file names (globbed test_*.cpp); cutOffWriteNotResent moved to test_verb_reply_kept)
- [x] CHK023 Are the regression tests for callers with "no check needed" named (Create, GlobalChange, SectionEdit, Proof E brief, industrial repair)? [Coverage, quickstart.md scenario 6] (reader R4619, 2026-12-24: right after a fix: the Proof E brief had no case; T019 case (d) added; factory_cli_route added to the regressions)

## Edge cases and scenarios

- [x] CHK024 Is whitespace-only text classed as empty? [Edge Case, Spec §Edge Cases] (reader R4619, 2026-12-24: right)
- [x] CHK025 Is a stop reason reported only on the last assistant line treated as reported? [Edge Case, Spec §Edge Cases] (reader R4619, 2026-12-24: right; claude_cli_stream.cpp:489-490 already falls back to the last assistant stop)
- [x] CHK026 Are cancel, Offline and Local-only outcomes kept out of the new codes? [Edge Case, Spec §Edge Cases] (reader R4619, 2026-12-24: right; cli_verb_transport.cpp:106-120 returns before the ok branch)
- [x] CHK027 Is the Ask case with no reported ending specified (shown with a notice, not refused)? [Coverage, Spec §FR-009, §Clarifications Q3] (reader R4619, 2026-12-24: right)
- [x] CHK028 Is the tool-loop case with no reported ending and tool calls specified? [Coverage, Spec §FR-011] (reader R4619, 2026-12-24: right; the final turn without tools, toolloop.cpp:304, was added)

## Notes

- `/speckit-implement` reads these markers and does not change them.
