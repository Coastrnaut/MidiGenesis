# Requirements Quality Checklist: Claude Code's own repeats (MG-4369)

**Purpose**: Check that the requirements for recording, limiting and classifying Claude Code's own repeats are complete,
clear and consistent before implementation
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reader who did not write the spec judged the requirement-quality item met. It does not mean the
code is done. All items are open for that reader (lead's rule); the author ticks none.

## Requirement Completeness

- [x] CHK001 Are all places that start Claude Code named as in scope for the variable (send, version and help check, usage reading, tool loop)? [Completeness, Spec §FR-004, Plan §Source Code] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004 and US2 scenario 1 name send, version, help, usage reading, tool loop. (That the code does not do it for version and help is judged in CHK020 and CHK033.))
- [x] CHK002 Are all records that must hold `repeats` named (cell record, stream record, factory attempt record, lane plan, lane records)? [Completeness, Spec §FR-002, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002, FR-006, data-model.md "repeats" heading and contract "Applies to" name cell, stream, attempt, lane plan, lane records.)
- [x] CHK003 Is every field of `repeats` defined with its type and meaning, including which fields a lane plan holds? [Completeness, Data model, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: data-model.md table gives type and meaning; "The lane plan holds only limit_requested and limit_confirmed"; code cliRepeatsJson / cliRepeatsPlanJson (claude_cli_stream.cpp:557-572) agrees.)
- [x] CHK004 Is the meaning of an absent `repeats` (not measured) stated, separately from count 0? [Completeness, Spec §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-003, US1 scenario 3, contract rule 1.)
- [x] CHK005 Are the places where the person sees the number of repeats listed (studio result line, factory status, lane report), with what each shows for 0 and above 0? [Completeness, Spec §FR-007, Clarifications] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The places are "factory status, the studio's result line, the lane's report". The brief part of the panel is a studio send with its own result line and shows nothing (src/gui/brief_editor.cpp:655-692; no "repeat" in that) -> right on second look, reader GG F3 at 5576d78127 (feat/mg-4369-no-silent-repeat), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: brief_editor.cpp:684, :704, :755; test_proof_e_gui.cpp:254-279
- [x] CHK006 Does the spec say what the factory does after a network fault (cell state, pause, the cells not yet sent, the person's "again" with cost wording)? [Completeness, Spec §FR-011] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-011 and Clarifications A3; code factory_run.cpp:266-271 and the halt factory.network.)

## Requirement Clarity

- [x] CHK007 Are the two structural shapes of a network fault defined so that a reader can decide any stream without its words? [Clarity, Spec §FR-009] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-009 (A) and (B); code claude_cli_stream.cpp:452-462 and cliMarkNoResultBreak.)
- [x] CHK008 Is "Claude Code's error mark" defined by the fields that carry it, and "without an HTTP status" by the absent field? [Clarity, Spec §FR-009, Research R3] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-009 names the field `error` = `unknown` and "no HTTP status on that message or the result"; R3 names api_error_status.)
- [x] CHK009 Are the three values of `came_back` defined without overlap (text before usage, usage before nothing)? [Clarity, Research R4, Data model] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: R4 gives the order text, usage, nothing; code uses the same order.)
- [x] CHK010 Is "ended by itself" in shape B separated from the product's wall limit, cancellation and Offline? [Clarity, Spec §FR-009] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-009 (B) in brackets; planted fault p4 red.)
- [x] CHK011 Is the guide's wording "asked for, not confirmed" fixed, and is the one event that may end it named exactly? [Clarity, Spec §FR-012] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-012: "one start that rides along with an already approved real send".)
- [x] CHK012 Is the plain-words message for a repeat in spite of the 0 specified (what it says, where it appears)? [Clarity, Spec §FR-007, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007 and contract "Shown to the person". Note: the real sentence is longer ("... by itself although no repeat was asked for (...); each repeat can use allowance."), same meaning.)

## Requirement Consistency

- [x] CHK013 Do the spec, data model and contract use the same field names (`repeats`, `limit_requested`, `limit_confirmed`, `count`, `lines`, `not_passed`, `network.came_back`)? [Consistency] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Same names in spec, data model, contract and code.)
- [x] CHK014 Is it consistent that the variable is set in every child environment and yet is not one of the isolation variables (four names stay)? [Consistency, Spec §FR-002, §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002 "isolation list keeps its four names", FR-004; tests test_claude_cli_provider.cpp:100, factory_config_dir_check.cpp:137.)
- [x] CHK015 Are 429 and 529 treated as refusals everywhere, and never as network faults? [Consistency, Spec §FR-010] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-010; test networkFaultSaysWhatCameBack rows rate_429 and overloaded.)
- [x] CHK016 Does the change of `unknown_events` agree with "old records unchanged" and with readers that add up fields? [Consistency, Spec Edge Cases, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case and contract rule 3 say the one field is not comparable; no field removed.)
- [x] CHK017 Is "the studio's consent wording stays unchanged" (FR-015) consistent with the guide's text and with the consent's claim "nothing is resent"? [Consistency, Spec §FR-012, §FR-015, Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-015 against FR-012: the guide does not claim the consent text says it. (See CHK033 for the sentence that MG-4398 made untrue.))

## Acceptance Criteria Quality

- [x] CHK018 Can each success criterion be measured with made-up streams and the stand-in program only? [Measurability, Spec §SC-001..SC-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: All made-up streams and the stand-in.)
- [x] CHK019 Are the planted faults named with the tests that must turn red (variable not passed, line not counted, the Ask view's old call without the sum)? [Measurability, Spec §SC-003, Quickstart] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-003, quickstart step 3 and T034 say one planted fault "skip api_retry in the reader" turns test_claude_cli_stream AND cli.factory_cli_retries red. There are two readers: p2 turned only test_claude_cli_stream red, p2b) -> right on second look, reader GG F3 at 5576d78127 (feat/mg-4369-no-silent-repeat), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: SC-003, quickstart step 3 and T034 name the two readers
- [x] CHK020 Is "every route" tied to a list that a reviewer can count? [Measurability, Spec §SC-002, Plan] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The list that can be counted (T002, T021) says version and help "already build their environment through buildCliEnvironment"; cli_studio_route.cpp:247-275 does not. And no test starts `--version` or `--help` and reads t) -> right on second look, reader GG F3 at 5576d78127 (feat/mg-4369-no-silent-repeat), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: askProgram uses buildCliEnvironment, cli_studio_route.cpp:239-249; questionsGetTheSendEnvironment

## Scenario and Edge Case Coverage

- [x] CHK021 Are repeats after part of the model's text covered, together with the rules for continued answers? [Coverage, Spec Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 2.)
- [x] CHK022 Is MG-4119's retry after a safety stop kept apart from `system/api_retry` lines? [Coverage, Spec Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 3; refusalRetries is a separate counter in the code.)
- [x] CHK023 Is a lane resumed on a new build, and a lane that is running while a new drop appears, addressed? [Coverage, Spec Edge Cases, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge cases and FR-006; test test_real_validation_cli.cpp:638.)
- [x] CHK024 Is a person's own value of 0 covered (still named)? [Edge Case, Clarifications, Spec §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 2, FR-005 "(any value, 0 included)".)
- [x] CHK025 Is an empty or unreadable program sum, on the consent's side and on the run's side, defined as no match? [Edge Case, Spec §FR-013] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-013; consentStale factory_run.cpp:527-541; anotherOrEmptyProgramSumIsStale red under p3.)

## Approvals, Plans and Privacy

- [x] CHK026 Does the spec state which approvals and plan hashes cover the environment, and that every factory entry point (command line, Run page, Ask view) names the program's sum? [Completeness, Spec §FR-013, Plan §Findings] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-013 and plan "Findings" 1-3; the three writers name the sum (factory_batch_cli.cpp:317, factory_run_page.cpp:366, factory_ask_view.cpp:186).)
- [x] CHK027 Is the wording-hash finding (stored, never compared) recorded as out of scope with its own id? [Scope, Spec Assumptions, Plan §Findings] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarifications (lead's decisions) and Assumptions name MG-4374.)
- [x] CHK028 Is it stated that only names, never values, of a person's variables are written, and that no stream text enters a record? [Privacy, Spec §FR-005, Constitution VII] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-005 names only; constitution VII line in the plan: no stream text in a record. The error word of a line is a class name, not text.)
- [x] CHK029 Is "another number needs the owner" stated so that no setting offers another number? [Completeness, Spec §FR-014] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-014.)

## Dependencies and Assumptions

- [x] CHK030 Is the assumption that Claude Code honours the variable marked as unconfirmed, with its consequence for the record? [Assumption, Spec Assumptions, §FR-012] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions 2 and FR-012.)
- [x] CHK031 Is the way the change reaches round2/factory-2 (cherry-pick of named commit groups) documented? [Dependency, Plan §Structure Decision] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Plan "Structure Decision", groups 1 and 2, T037.)
- [x] CHK032 Is the separate amendment of MG-1364 AC-1 named as out of scope here? [Scope, Spec Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions, MG-1364 AC-1.)

## Public pages (PM rule, 2026-12-23)

- [x] CHK033 Which public page names this behaviour, and does it change with this feature? (docs/cli/README.md, the (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Page: docs/cli/README.md:785-820. Two sentences are untrue: lines 788-790 ("the version, help and usage checks now sets CLAUDE_CODE_MAX_RETRIES=0", see CHK020) and the last sentence before "Whether a refusal stops" ("The) -> right on second look, reader GG F3 at 5576d78127 (feat/mg-4369-no-silent-repeat), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: docs/cli/README.md:768-771 true now
  section after the rate-limit paragraph, changes; the studio's consent wording does not, FR-015) [Completeness, Spec §FR-011, §FR-015]

## Notes

- `/speckit-implement` reads these markers and does not change them.
