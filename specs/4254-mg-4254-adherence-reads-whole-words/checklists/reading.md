# Requirements Quality Checklist: brief reading in the adherence check (MG-4254)

**Purpose**: Unit tests for the requirements of MG-4254: stored against new readings, report fields, refusals, recorded
results, test coverage with planted faults.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code. Boxes
stay open for the lead's review (2026-12-23). `/speckit-implement` reads these boxes and does not change them.

## Requirement Completeness

- [x] CHK001 Is the reading for every way a brief reaches the check stated (typed `--prompt`, `--brief` file, MCP brief object, studio card, `studio adherence`, studio auto, autonomy spec)? [Completeness, Spec §FR-002, §FR-003, Clarifications] (reader round3-read-o: RIGHT, FR-002, FR-003, Clarifications Q1, Q2)
- [x] CHK002 Are the allowed values of the mark and the refusal code and message stated? [Completeness, Spec §FR-001, contracts/brief-reading.md §1] (reader round3-read-o: RIGHT, FR-001, contract 1)
- [x] CHK003 Is what the report adds named for each report kind (prompt object, studio brief-target report)? [Completeness, Spec §FR-004] (reader round3-read-o: RIGHT)
- [x] CHK004 Is the note's wording and the condition for writing it defined? [Completeness, Spec §FR-005, contract §4] (reader round3-read-o: RIGHT, FR-005, contract 4)
- [x] CHK005 Are the docs, MCP schema and interface index named as deliverables? [Completeness, Spec §FR-008] (reader round3-read-o: RIGHT, FR-008)

## Requirement Clarity

- [x] CHK006 Is "new brief" defined without depending on when a file was written (typed text only; files and objects by their mark)? [Clarity, Spec §FR-003, Assumptions] (reader round3-read-o: RIGHT)
- [x] CHK007 Is "the same rules as the plan" tied to one named reading (the newest, the one a new song brief is planned with)? [Clarity, Spec §FR-003, Assumptions] (reader round3-read-o: RIGHT)
- [x] CHK008 Is "recorded results stay" stated as which report parts are unchanged and which keys are added? [Clarity, Spec §FR-006] (reader round3-read-o: RIGHT)

## Requirement Consistency

- [x] CHK009 Does the mark follow the song brief's MG-3948 mark (absent = 1, 1 never written, 2..newest)? [Consistency, Clarifications Q3, Spec §FR-001] (reader round3-read-o: RIGHT, Clarifications Q3)
- [x] CHK010 Do the studio card and `adherence --prompt` read the same way, so the card still lists what the CLI marks unmet? [Consistency, Spec §FR-003, research.md] (reader round3-read-o: RIGHT)
- [x] CHK011 Does the findings run read the prompt with the same reading as the adherence items? [Consistency, Spec §Edge Cases] (reader round3-read-o: RIGHT, Edge Cases)

## Acceptance Criteria Quality

- [x] CHK012 Does each AC have a measurable criterion and a planted fault (SC-001 earliest reading planted; SC-003 newest planted for unmarked; SC-004 reading left out)? [Measurability, Spec §SC-001..SC-004] (reader round3-read-o: RIGHT)
- [x] CHK013 Is the table of texts with words inside words sized (at least 10 rows) and limited to made-up sentences? [Measurability, Spec §SC-002, §FR-009] (reader round3-read-o: RIGHT)

## Scenario and Edge Case Coverage

- [x] CHK014 Are briefs without a prompt (MGL plan, sidecar, field-only, mark without prompt) covered? [Coverage, Spec §FR-007, §Edge Cases] (reader round3-read-o: RIGHT)
- [x] CHK015 Are wrong marks (1, above the newest, a string, a fraction) covered with the outcome (nothing reported)? [Edge Case, Spec US2 scenario 4, §SC-005] (reader round3-read-o: RIGHT, US2-4, SC-005)
- [x] CHK016 Is a text both readings read the same covered (no note; only the reading number new)? [Coverage, Spec US1 scenario 3, US2 scenario 3] (reader round3-read-o: RIGHT)

## Dependencies and Assumptions

- [x] CHK017 Are the recorded evidence entries that read the adherence check named, with why they do not change? [Assumption, Spec §Assumptions, research.md] (reader round3-read-o: RIGHT, Assumptions)
- [x] CHK018 Is the base (fix/brief-faults ac0b4c1225, reading 3) and the build order (one shared build after the gate) stated? [Dependency, Spec §Assumptions] (reader round3-read-o: RIGHT, Assumptions)
- [x] CHK019 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23 (reader EE at 4af90482cd): docs/cli/README.md:3178-3187, docs/mcp/README.md:890-892, docs/guides/quickstart.md:596-597; they change

## Notes

- Review 2026-12-23 (agent): every item is met by the spec, plan and contract as written; boxes stay open for the lead.
