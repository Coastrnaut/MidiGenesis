# Sending Requirements Checklist: MG-4619 cut-off or empty Claude Code reply

**Purpose**: Unit tests for the requirements: cut-off and empty reply handling, no resend or silent switch, privacy, owner
texts, plants and test names
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement quality criterion met, not that code is done.
Boxes are left open on the lead's instruction until the review.

## Requirement Completeness

- [ ] CHK001 Is the handling of each way a reply can end (end_turn, max_tokens, context window, not reported, unknown value, empty) specified for every caller in R174? [Completeness, Spec §FR-001..FR-011, contracts/cli-cut-off.md]
- [ ] CHK002 Is "not reported" defined, and is it kept separate from a reported but unknown stop reason? [Clarity, Spec §FR-001, plan "Design by FR"]
- [ ] CHK003 Are the Proof E writer's refusal outcome, code, message and the state of the draft branch all specified? [Completeness, Spec §FR-007]
- [ ] CHK004 Is the exact condition for "the song is cut off" stated, and kept apart from ordinary reader errors that still go to repair? [Clarity, Spec §Clarifications Q1, §FR-007]
- [ ] CHK005 Is the repair "shorter block" rule measurable (unit, compared against what, and when it applies)? [Measurability, Spec §FR-008, §Clarifications Q4]
- [ ] CHK006 Are the new call-record keys, their values when nothing is reported, and the schema-version decision documented? [Completeness, Spec §FR-006, data-model.md]
- [ ] CHK007 Are the new fixtures (`max_tokens.jsonl`, `empty_result.jsonl`) and their synthetic origin specified? [Completeness, Spec §Key Entities, research.md D10]

## Requirement Consistency

- [ ] CHK008 Is the CLI route's cut-off rule consistent with the API route's `route.api.reply_cut_off` (same sentence, refusal, never applied)? [Consistency, Spec §FR-004]
- [ ] CHK009 Is the departure from the ledger acceptance ("same normalizeResponse") stated with its reason and the follow-up wording note? [Conflict, Spec §Assumptions, §Clarifications Q2]
- [ ] CHK010 Are the departures from R174 row 1 (narrowed writer refusal) and from the empty-reply code naming recorded? [Consistency, research.md "R174 rows folded in"]
- [ ] CHK011 Do the factory rules for max_tokens (held) and the verb rule (refused) stay deliberately different, and is that stated? [Consistency, Spec §Edge Cases]

## No resend, no silent switch

- [ ] CHK012 Is it stated that no refusal or failure in this feature leads to an automatic resend? [Completeness, Spec §FR-012]
- [ ] CHK013 Is it stated that no outcome switches to another provider or route, including the API route? [Completeness, Spec §FR-012]
- [ ] CHK014 Is the number of sends after a refused Proof E write measurable? [Measurability, Spec §SC-002]

## Privacy and storage

- [ ] CHK015 Is it specified that no new copy of reply text is stored, and that the existing reply file is the only stored text? [Completeness, Spec §FR-013]
- [ ] CHK016 Is the treatment of raw transcripts (opt-in, unchanged) stated? [Clarity, Spec §FR-013]

## Owner texts

- [ ] CHK017 Is every new or changed user-visible sentence listed with its FR and marked "waits for the owner's yes"? [Completeness, Spec §Owner texts]
- [ ] CHK018 Is it stated that no text sent to the AI changes? [Completeness, Spec §Functional Requirements]
- [ ] CHK019 Is the reused API sentence (T1) marked, even though it is not new wording? [Consistency, Spec §FR-004]

## Plants and test names

- [ ] CHK020 Does every FR name a plant and the test that goes red? [Traceability, Spec §FR-001..FR-013, quickstart.md]
- [ ] CHK021 Does a plant cover the missing-stop-reason case? [Coverage, Spec §FR-001 P1, §FR-007 P7]
- [ ] CHK022 Is each named test file real in the code copy, and does each new test name say what it proves? [Clarity, plan Technical Context]
- [ ] CHK023 Are the regression tests for callers with "no check needed" named (Create, GlobalChange, SectionEdit, Proof E brief, industrial repair)? [Coverage, quickstart.md scenario 6]

## Edge cases and scenarios

- [ ] CHK024 Is whitespace-only text classed as empty? [Edge Case, Spec §Edge Cases]
- [ ] CHK025 Is a stop reason reported only on the last assistant line treated as reported? [Edge Case, Spec §Edge Cases]
- [ ] CHK026 Are cancel, Offline and Local-only outcomes kept out of the new codes? [Edge Case, Spec §Edge Cases]
- [ ] CHK027 Is the Ask case with no reported ending specified (shown with a notice, not refused)? [Coverage, Spec §FR-009, §Clarifications Q3]
- [ ] CHK028 Is the tool-loop case with no reported ending and tool calls specified? [Coverage, Spec §FR-011]

## Notes

- `/speckit-implement` reads these markers and does not change them.
