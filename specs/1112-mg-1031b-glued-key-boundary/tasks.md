# Tasks: Glued key tokens in free-text redaction (MG-1031b)

**Input**: `specs/1112-mg-1031b-glued-key-boundary/` (spec, plan, research, data-model, contracts/redaction-glued.md)

**Tests**: required (spec FR-005..FR-007, SC-001..SC-004); planted fake values only, offline.

## Phase 1: Setup

- [X] T001 Record the repository false-positive searches and their counts before the change (research R1) in `specs/1112-mg-1031b-glued-key-boundary/evidence/false-positives.md`: the exact `git grep -P` text for each glued form, tracked files only, the match count, and a reviewed list of every match

## Phase 2: Foundational

- [X] T002 Add the second-stage glued pass to `src/ai/secret_scan.cpp`: after the third-party `boundaryPass` in `secretPasses` when `ext` is true, replace GitHub ("`gh` + `p o u s r` + `_` + at least 20 letters or digits"), AWS ("`AKIA` + exactly 16 capital letters or digits") and Slack ("`xox` + `a b p r s` + `-` + at least 10 letters, digits or `-`") keys after any byte, and generic `sk-` keys ("at least 20 key characters") whose previous byte is `-` or `_`, with `[secret]`, keeping the prefix and counting one secret each; per family remember the end of the last failed scan so no run is rescanned (FR-006)

## Phase 3: User Story 1 - glued keys redacted (P1)

- [X] T003 [US1] Golden rows in `tests/core_standalone/secret_scan_check.cpp` (`golden` case): at least 16 planted fake glued keys over the four families and the prefixes letter, digit, `-`, `_` (`req-ghp_` + 20, `token_AKIA` + 16, `id-xoxb-` + 10, `x_sk-` + 20, start, middle and end of text, inside a JSON string, after `[secret]`), each expected with the prefix kept and one count

## Phase 4: User Story 2 - ordinary words kept (P1)

- [X] T004 [US2] Golden rows (kept unchanged) in `tests/core_standalone/secret_scan_check.cpp`: `task-and-proposal-command-name`, `risk-full-and-access-fail-xx`, `req-ghp_` + 19 characters, `idAKIA` + 15, `x_sk-` + 19

## Phase 5: User Story 3 - hostile inputs (P2)

- [X] T005 [US3] Adversarial rows (1 MiB each) in `tests/core_standalone/secret_scan_check.cpp` (`adversarial` case): `_sk-` repeated, `xoxa-` repeated, `aghp_` repeated, `-AKIA` repeated, `a-` + `xoxb-` repeated

## Phase 6: Polish

- [ ] T006 Build `mg_core_tests` and run `^core\.(secret_scan_|redaction_parity|leak_check)` and `^(governance|docs)\.` through the test token; if `core.redaction_parity` reports a new difference, confirm each is a glued key and list it in its expected-difference list in `tests/core_standalone/redaction_parity_check.cpp`; record the results in `specs/1112-mg-1031b-glued-key-boundary/evidence/targeted-tests.md`

## Dependencies

T001 first (before the code change); T002 before T003-T005; T003-T005 touch one file (sequential); T006 last.

## Implementation Strategy

MVP: T001-T003. Then T004, T005, T006.
