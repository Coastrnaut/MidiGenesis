# Requirements Quality Checklist: Claude Code's own repeats (MG-4369)

**Purpose**: Check that the requirements for recording, limiting and classifying Claude Code's own repeats are complete,
clear and consistent before implementation
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reader who did not write the spec judged the requirement-quality item met. It does not mean the
code is done. All items are open for that reader (lead's rule); the author ticks none.

## Requirement Completeness

- [ ] CHK001 Are all places that start Claude Code named as in scope for the variable (send, version and help check, usage reading, tool loop)? [Completeness, Spec §FR-004, Plan §Source Code]
- [ ] CHK002 Are all records that must hold `repeats` named (cell record, stream record, factory attempt record, lane plan, lane records)? [Completeness, Spec §FR-002, §FR-006]
- [ ] CHK003 Is every field of `repeats` defined with its type and meaning, including which fields a lane plan holds? [Completeness, Data model, Contract]
- [ ] CHK004 Is the meaning of an absent `repeats` (not measured) stated, separately from count 0? [Completeness, Spec §FR-003]
- [ ] CHK005 Are the places where the person sees the number of repeats listed (studio result line, factory status, lane report), with what each shows for 0 and above 0? [Completeness, Spec §FR-007, Clarifications]
- [ ] CHK006 Does the spec say what the factory does after a network fault (cell state, pause, the cells not yet sent, the person's "again" with cost wording)? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK007 Are the two structural shapes of a network fault defined so that a reader can decide any stream without its words? [Clarity, Spec §FR-009]
- [ ] CHK008 Is "Claude Code's error mark" defined by the fields that carry it, and "without an HTTP status" by the absent field? [Clarity, Spec §FR-009, Research R3]
- [ ] CHK009 Are the three values of `came_back` defined without overlap (text before usage, usage before nothing)? [Clarity, Research R4, Data model]
- [ ] CHK010 Is "ended by itself" in shape B separated from the product's wall limit, cancellation and Offline? [Clarity, Spec §FR-009]
- [ ] CHK011 Is the guide's wording "asked for, not confirmed" fixed, and is the one event that may end it named exactly? [Clarity, Spec §FR-012]
- [ ] CHK012 Is the plain-words message for a repeat in spite of the 0 specified (what it says, where it appears)? [Clarity, Spec §FR-007, Contract]

## Requirement Consistency

- [ ] CHK013 Do the spec, data model and contract use the same field names (`repeats`, `limit_requested`, `limit_confirmed`, `count`, `lines`, `not_passed`, `network.came_back`)? [Consistency]
- [ ] CHK014 Is it consistent that the variable is set in every child environment and yet is not one of the isolation variables (four names stay)? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK015 Are 429 and 529 treated as refusals everywhere, and never as network faults? [Consistency, Spec §FR-010]
- [ ] CHK016 Does the change of `unknown_events` agree with "old records unchanged" and with readers that add up fields? [Consistency, Spec Edge Cases, Contract]
- [ ] CHK017 Is "the studio's consent wording stays unchanged" (FR-015) consistent with the guide's text and with the consent's claim "nothing is resent"? [Consistency, Spec §FR-012, §FR-015, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK018 Can each success criterion be measured with made-up streams and the stand-in program only? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK019 Are the planted faults named with the tests that must turn red (variable not passed, line not counted, the Ask view's old call without the sum)? [Measurability, Spec §SC-003, Quickstart]
- [ ] CHK020 Is "every route" tied to a list that a reviewer can count? [Measurability, Spec §SC-002, Plan]

## Scenario and Edge Case Coverage

- [ ] CHK021 Are repeats after part of the model's text covered, together with the rules for continued answers? [Coverage, Spec Edge Cases]
- [ ] CHK022 Is MG-4119's retry after a safety stop kept apart from `system/api_retry` lines? [Coverage, Spec Edge Cases]
- [ ] CHK023 Is a lane resumed on a new build, and a lane that is running while a new drop appears, addressed? [Coverage, Spec Edge Cases, §FR-006]
- [ ] CHK024 Is a person's own value of 0 covered (still named)? [Edge Case, Clarifications, Spec §FR-005]
- [ ] CHK025 Is an empty or unreadable program sum, on the consent's side and on the run's side, defined as no match? [Edge Case, Spec §FR-013]

## Approvals, Plans and Privacy

- [ ] CHK026 Does the spec state which approvals and plan hashes cover the environment, and that every factory entry point (command line, Run page, Ask view) names the program's sum? [Completeness, Spec §FR-013, Plan §Findings]
- [ ] CHK027 Is the wording-hash finding (stored, never compared) recorded as out of scope with its own id? [Scope, Spec Assumptions, Plan §Findings]
- [ ] CHK028 Is it stated that only names, never values, of a person's variables are written, and that no stream text enters a record? [Privacy, Spec §FR-005, Constitution VII]
- [ ] CHK029 Is "another number needs the owner" stated so that no setting offers another number? [Completeness, Spec §FR-014]

## Dependencies and Assumptions

- [ ] CHK030 Is the assumption that Claude Code honours the variable marked as unconfirmed, with its consequence for the record? [Assumption, Spec Assumptions, §FR-012]
- [ ] CHK031 Is the way the change reaches round2/factory-2 (cherry-pick of named commit groups) documented? [Dependency, Plan §Structure Decision]
- [ ] CHK032 Is the separate amendment of MG-1364 AC-1 named as out of scope here? [Scope, Spec Assumptions]

## Public pages (PM rule, 2026-12-23)

- [ ] CHK033 Which public page names this behaviour, and does it change with this feature? (docs/cli/README.md, the
  section after the rate-limit paragraph, changes; the studio's consent wording does not, FR-015) [Completeness, Spec §FR-011, §FR-015]

## Notes

- `/speckit-implement` reads these markers and does not change them.
