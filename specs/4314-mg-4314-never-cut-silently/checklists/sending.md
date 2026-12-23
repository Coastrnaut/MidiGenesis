# Sending Checklist: MG-4314 A text for an AI is never cut silently

**Purpose**: Are the requirements about privacy, cost and honest messages complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to a reviewer who did not write the spec. `[x]` means that the requirement is written well enough.
It does not mean that the code is done.

## Requirement Completeness

- [x] CHK001 Is there one complete list of the routes to an AI, and does the spec point to it? [Completeness, Spec §FR-001] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-001 points to "the list"; Words: "The complete list is in research.md"; section 2 has R1-R14 and C1-C8; converge.md maps each to a factory entry.)
- [x] CHK002 Does the list give, for each route, the limit today, what the person sees and what goes out? [Completeness, research §2] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Both tables have limit, what the person sees, what goes out (C table: budget column; "limit of the chain" in the line above it).)
- [x] CHK003 Is it defined what counts as "booked", so that every kind of booking is covered? [Completeness, Spec §Words, §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Words "Booked".)
- [x] CHK004 Are budgets outside the provider's own layers named one by one? [Completeness, Spec §FR-009] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-009 names four; code asks first at parallel_roles.cpp:234, role_output_budget.cpp:131, batch_campaign.cpp:806, retry_policy.cpp:432.)
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-017] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/guides/privacy-security.md:41-42, 122-149 (Long texts), 483, 656, 720; docs/guides/ai-composer.md:151, 620-621; docs/cli/README.md:3663, 4283. The sentences agree with privacy.cpp:368-439 and studio_critique_s5a.cpp)
- [x] CHK006 Are all texts in the program that speak of a cut named: provider window, payload view, privacy summary? [Completeness, Spec §FR-012, §FR-013] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Provider window, payload view, privacy summary (payload.cpp:122, privacy_summary.cpp:69, send_report.cpp); no other text in src/gui or src/qt speaks of a cut request.)

## Requirement Clarity

- [x] CHK007 Is the limit a number with a unit, and is it clear which text it applies to? [Clarity, Spec §FR-004, §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: 400,000 bytes for one message.)
- [x] CHK008 Is it clear whether the size is counted before or after private data is replaced? [Clarity, Spec §Words] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Words "Size": after private data was replaced.)
- [x] CHK009 Is it clear what happens at exactly the limit and one byte above it? [Clarity, Spec §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-005; tooLong() is `>`.)
- [x] CHK010 Is the content of the refusal's message defined so that two people would write the same facts? [Clarity, Spec §FR-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002 names four facts; the contract gives the sentence.)
- [x] CHK011 Is the message free of any part of the person's text? [Clarity, contracts/refusal.md] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Contract "The message holds no part of the text".)

## Requirement Consistency

- [x] CHK012 Do the routes with a limit of their own have the same numbers in the spec, the research and the contract? [Consistency, Spec §FR-004, §FR-016] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: 400,000 / 1,048,576 / 51,698 / 48,000 the same in FR-004, FR-016, research, contract and on the page. (Role prompt 8,192 is in research and on the page, not in FR-004; it never had 20,000 in effect.))
- [x] CHK013 Is the rule "whole or refused" consistent with the tool loop's own limit for tool answers? [Consistency, Spec §FR-001, §FR-010] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-010, US3 sc. 3, D5.)
- [x] CHK014 Do the requirements keep the wording that is sent, the factory's bytes, the payload hash, the consent wording and the usage guard unchanged? [Consistency, Spec §FR-007, §FR-015] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007, FR-015.)

## Acceptance Criteria Quality

- [x] CHK015 Can each success criterion be judged by counting requests, bookings or bytes? [Measurability, Spec §SC-001 to §SC-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-001 to SC-004 are counts.)
- [x] CHK016 Does a criterion exist that fails when the old limit is put back? [Measurability, Spec §SC-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-003 with T027/T030.)

## Scenario Coverage

- [x] CHK017 Are requirements written for the later requests of one action: tool turns, repair turns, several alternatives? [Coverage, Spec §Story 3, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US3 and edge case 5.)
- [x] CHK018 Is it defined what stays booked when the first request went out and the second is refused? [Coverage, Spec §Story 3] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US3 sc. 2.)
- [x] CHK019 Is it defined where the person reads the reason on each route that a person can start? [Coverage, Spec §FR-011] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-011 lists each place.)
- [x] CHK020 Is the order of the refusal and the question for consent defined? [Coverage, Spec §FR-008] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-008, US2 sc. 3; api_verb_transport.cpp:78 asks before consent.)

## Edge Case Coverage

- [x] CHK021 Is a limit in the middle of a letter covered? [Edge Case, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 2.)
- [x] CHK022 Is a text that cannot be checked for private data covered? [Edge Case, Spec §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-006.)
- [x] CHK023 Are many messages, each under the limit, covered? [Edge Case, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 4.)
- [x] CHK024 Is a wrong link in the audit after a refusal covered? [Edge Case, Spec §FR-014] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-014.)

## Dependencies & Assumptions

- [x] CHK025 Is the higher cost of a longer text named, with the reason why no new question is needed? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumption 2.)
- [x] CHK026 Is it said which cuts stay because they announce themselves, and why? [Assumption, Spec §Assumptions, research §5] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The Assumptions name only cuts that announce themselves. One cut stays that does NOT: a constraint over 120 bytes in the song summary for a role is shortened without a mark (research section 5; src/orchestration/context_) -> right on second look, reader GG F5 at fdb27e3879 (feat/mg-4314-never-cut-silently), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: FR-018, context_compression.cpp:42-51 shortened_from_bytes
- [x] CHK027 Is the dependency on the next batch named, with the sentences that must change after it? [Dependency, Spec §Assumptions, plan] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions last bullet, FR-017, T028.)
- [x] CHK028 Is the case of a local server with an unknown context length named as a known limit? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions.)

## Notes

- `/speckit-implement` reads the state of the boxes and does not change it.
