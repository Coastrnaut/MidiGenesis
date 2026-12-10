---

description: "Task list for MG-1015 42-entry crosswalk"
---

# Tasks: 42-entry crosswalk (MG-1015, F31-A)

**Input**: Design documents from `specs/1015-mg-1015-42-entry-crosswalk/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/crosswalk-check.md, quickstart.md

**Tests**: requested by the spec (FR-007, FR-010, FR-011, FR-012); the self-test cases and the call-provenance cases
are written first and seen to fail (or not run) before the data and the check exist.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the folder `tests/evidence/entries/crosswalk/` with a `CMakeLists.txt` header comment (MG-1015, R8F31-AC01/AC03, Qt-free, offline) and add one `include("${CMAKE_CURRENT_LIST_DIR}/crosswalk/CMakeLists.txt")` line at the end of `tests/evidence/entries/CMakeLists.txt`

## Phase 2: Foundational

- [X] T002 Write the header line of `tests/evidence/entries/crosswalk/entries.tsv` exactly as data-model.md: `id purpose feature r6 frozen_sha256 input_class depends_on call_provenance disposition kept_invariants successor historical_commit approval reviewer approval_date notes` (tab-separated, UTF-8, LF)

## Phase 3: User Story 1 - every registered entry has one reviewed row (P1) MVP

**Goal**: 42 rows, held equal to the registration files by `evidence.r8_crosswalk`.
**Independent test**: `cmake -DREPO=. -P tests/evidence/entries/crosswalk/crosswalk.cmake` prints `r8_crosswalk: OK 42 rows; kit-operation 6, invariant-tests 18, retire 15, research-decides 3; pending 42, approved 0, rejected 0`.

- [X] T003 [US1] Write the self-test coverage cases first in `tests/evidence/entries/crosswalk/crosswalk_selftest.cmake`: derive planted crosswalks at test time from the committed file into the test's binary-dir work folder (missing E09 row, unknown E12 row, duplicate E01 row, empty purpose, empty successor, disposition `keep`, approval `maybe`, `approved` without reviewer/date, frozen_sha256 of E05 changed, feature of E06 changed, depends_on of E39 changed, call_provenance of E17 changed, a `;` inside notes); each must exit non-zero and print `crosswalk: FAIL <id> <field>` naming the expected id and field; the unmodified copy must pass, and a CRLF copy of it must pass too
- [X] T004 [US1] Implement the check in `tests/evidence/entries/crosswalk/crosswalk.cmake` per contracts/crosswalk-check.md: read REGISTRY (`entries[].id/feature/r6/depends_on/studio_steps`) and FROZEN (`entries` object) with `string(JSON)`; read CROSSWALK with `file(STRINGS)` (strip a trailing CR, so CRLF checkouts read the same); header must match exactly; every row 16 fields; field rules verbatim from data-model.md: disposition in `kit-operation|invariant-tests|retire|research-decides`, approval in `pending|approved|rejected`, reviewer/approval_date `-` when pending and set (date `YYYY-MM-DD`) otherwise, input_class in `dev-inputs|holdout-input`, frozen_sha256 64 hex equal to frozen.json, depends_on = registry list joined with `,` or `none`, call_provenance = studio_steps joined with ` | ` or `none`, historical_commit 40 hex, kept_invariants non-empty (`-` allowed only for retire rows with nothing kept), no tab/`;`/`[`/`]` in any field (checked on the raw line before list splitting); coverage both ways (missing, unknown, duplicate); print one `crosswalk: FAIL <id> <field>: <detail>` line per problem and the OK summary with totals
- [X] T005 [US1] Commit reachability in `tests/evidence/entries/crosswalk/crosswalk.cmake`: `find_program(git)`; if absent, not a work tree (`git rev-parse --is-inside-work-tree`), or `git rev-parse --is-shallow-repository` is `true`, print `crosswalk: commits not verified`; otherwise `git cat-file -e <sha>^{commit}` once per distinct commit and fail rows whose commit does not resolve; print `crosswalk: commits verified`
- [X] T006 [US1] Fill the 42 rows of `tests/evidence/entries/crosswalk/entries.tsv` from repository files only: id, feature, r6, depends_on, call_provenance from `scripts/experiments/evidence_registry.json`; frozen_sha256 from `scripts/experiments/frozen.json`; input_class `holdout-input` for E43 and E63, `dev-inputs` otherwise; purpose, kept invariants and successor from the F31 planning defaults (spec FR-003, FR-005; E41 successor F13 with the closing note; E51/E52 successor F34 MG-1049/MG-1050; invariant-tests rows successor MG-1016 (E08: `MG-1016, MG-1085 (AC06 recovery)`); kit-operation rows successor F46 kit MG-1042..MG-1046; retire rows successor MG-1085); disposition per FR-003; historical_commit `3190b5597e03c27e7654af6060f7b9c455e4675c`; approval `pending`, reviewer `-`, approval_date `-`
- [X] T007 [US1] Register `evidence.r8_crosswalk` (`${CMAKE_COMMAND} -DREPO=${PROJECT_SOURCE_DIR} -P .../crosswalk.cmake`, LABELS evidence, TIMEOUT 120, PASS_REGULAR_EXPRESSION `r8_crosswalk: OK 42 rows`, FAIL_REGULAR_EXPRESSION `crosswalk: FAIL`) and `evidence.r8_crosswalk_selftest` (`-DREPO -DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8-crosswalk-selftest -P .../crosswalk_selftest.cmake`, PASS_REGULAR_EXPRESSION `r8_crosswalk_selftest: OK`) in `tests/evidence/entries/crosswalk/CMakeLists.txt`

## Phase 4: User Story 2 - a missing or unapproved row blocks retirement (P1)

**Goal**: `-DRETIRE=<id>` answers allowed or one named refusal.
**Independent test**: `cmake -DREPO=. -DRETIRE=E09 -P tests/evidence/entries/crosswalk/crosswalk.cmake` prints `crosswalk: retire E09: refused: research approval pending`.

- [X] T008 [US2] Add the query cases to `tests/evidence/entries/crosswalk/crosswalk_selftest.cmake` first: E09 row removed → `refused: no crosswalk row`; committed copy E09 → `refused: research approval pending`; E03 (kit-operation) → `refused: disposition is not retire`; E47 (research-decides) → `refused: disposition is not retire`; E09 approval `rejected` with reviewer and date → `refused: approval rejected`; E09 approved with reviewer `test-reviewer`, date `2026-12-09` and historical_commit = `git rev-parse HEAD` → `allowed` (skipped with a printed note when history is unavailable); same row with commit `0000000000000000000000000000000000000000` → `refused: historical commit not reachable` (the coverage check reports that row too; the query line is still printed)
- [X] T009 [US2] Implement `-DRETIRE=<id>` in `tests/evidence/entries/crosswalk/crosswalk.cmake`: answer after the checks, reasons in the order "no crosswalk row", "disposition is not retire", "approval rejected", "research approval pending", "historical commit not reachable" (history unavailable counts as not reachable); exactly one line `crosswalk: retire <id>: allowed` (exit 0) or `crosswalk: retire <id>: refused: <reason>` (exit non-zero); a missing row is answered even though coverage also fails

## Phase 5: User Story 3 - recorded call config/program mismatch refused (P2)

**Goal**: R8F31-AC03 on hand-written synthetic call lists.
**Independent test**: `ctest -R ^evidence\.r8_call_provenance$`.

- [X] T010 [US3] Write `tests/evidence/entries/crosswalk/test_call_provenance.cpp` (links mg_evidence_lib, includes `entries/recorded.h`): hand-written E17-shaped list (`studio reproduce` with config `{"engine_mode":"boundary-aware"}`, then `studio analyze`) and E43-shaped list (`studio lab plant`); cases: config-only change at position 1 → kind `changed`, position 1, expected/actual config equal to the hand-written values; program-only change at 0 → `changed`, both programs; argv-only change → `changed` at that position; equal lists → null; print `FAIL: <case>` per failed check and `r8_call_provenance: OK` at the end; exit 1 on any failure
- [X] T011 [US3] Register `mg_evidence_r8_call_provenance_tests` and `evidence.r8_call_provenance` in `tests/evidence/entries/crosswalk/CMakeLists.txt` inside `if(TARGET mg_evidence_lib)` (mg_apply_flags, LABELS evidence, TIMEOUT 120, PASS_REGULAR_EXPRESSION `r8_call_provenance: OK`, FAIL_REGULAR_EXPRESSION `FAIL:`)
- [X] T012 [US3] Mutation run once (not committed): remove `"config"` from the key in `tools/evidence/entries/recorded.cpp` callLogDifference, build only the test target, run it, see the config-only case fail; restore the file (`git diff --exit-code tools/evidence/entries/recorded.cpp`), rebuild, rerun green; save the log as `specs/1015-mg-1015-42-entry-crosswalk/evidence/mutation-config-blind.txt`

## Phase 6: Polish

- [X] T013 Configure and build through the build token (`agent-ninja-release`, `-j 8`, below-normal), then run `ctest --preset agent-ninja-release -R "^evidence\.r8_(crosswalk|crosswalk_selftest|call_provenance)$" -j 4 --timeout 900` and `-R "^(governance|docs)\."` and the touched-area `evidence.r7_entries_unit`, through the test token; save logs under `specs/1015-mg-1015-42-entry-crosswalk/evidence/`
- [X] T014 Confirm FR-013: `git diff --stat c4b46f8aa -- tools/evidence/entries scripts/experiments .autonomy/ledger.json` is empty; record in `specs/1015-mg-1015-42-entry-crosswalk/evidence/scope.txt`

## Dependencies

- T001 → T002 → US1 (T003 → T004 → T005 → T006 → T007) → US2 (T008 → T009) → US3 (T010 → T011 → T012) → T013 → T014.
- US3 is independent of US1/US2 (different files) and may run beside them.

## Parallel opportunities

- T010 [US3] can be written while T004..T009 are in progress (different file); builds are serialized by the token.

## Implementation strategy

MVP = US1 (coverage check and data). US2 adds the guard MG-1085 uses. US3 adds the AC03 proof. One build at the end
(only US3 needs a compile).

## Phase 7: Convergence

- [X] T015 Add a case to `tests/evidence/entries/crosswalk/crosswalk_selftest.cmake` that runs the retirement query on the committed crosswalk for every one of its 42 ids and requires `refused` for each (42 of 42) per SC-003 (partial)
