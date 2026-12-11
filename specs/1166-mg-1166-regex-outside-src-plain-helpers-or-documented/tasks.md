# Tasks: Regex outside src: plain helpers or documented (MG-1166)

**Input**: specs/1166-mg-1166-regex-outside-src-plain-helpers-or-documented/ (spec.md, plan.md, research.md R1-R6, data-model.md, contracts/, quickstart.md)

**Tests**: requested (FR-004, FR-005, FR-010): `governance.regex_budget`, its negative companion, `core.plain_text`, planted before/after runs per conversion.

**Start condition**: after MG-1028 (dead checks removed). Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit the 23 registration paths, the repath.cpp list, frozen scripts or `*frozen.json`-pinned files (FR-008, FR-009). Eng-support Python runs with `python -I`.

## Phase 1: Setup

- [ ] T001 Take the baseline with the FR-011 counting rule over src/, tools/, tests/, cmake/ and docs/lab/eng-support/tools/*.py into specs/1166-mg-1166-regex-outside-src-plain-helpers-or-documented/evidence/baseline.txt (per file and total)
- [ ] T002 [P] Write tools/repo_check/regex-skip-paths.txt (`path<TAB>reason`, reason generated, vendored or frozen) after checking every `*frozen.json` and the registration list (FR-009)
- [ ] T003 [P] Create tests/governance/regex_budget/planted/ with: a new pattern use, a grown allowlist, an entry without comment, an entry without example, and pattern text inside a `fixtures/` file that passes (FR-010)

## Phase 2: Foundational

- [ ] T004 Add include/midigenesis/core/plain_text.h and src/core/plain_text.cpp (`mg::text`: starts_with, ends_with, split_on, trim, all_digits, all_hex, equals, is_one_of, between; one-line comment each; standard library only) and tests/core/plain_text_test.cpp registered as `core.plain_text` (FR-002, FR-015)
- [ ] T005 Implement tools/repo_check/checks/regex_budget.cpp (`mg_repo_check regex-budget`): FR-011 counting with enclosing-function attribution, allowlist `size N` vs rows and vs the merge-base N (or `--base-size N` for planted trees), comment and example required, skip list, protected registration paths reported, src/ reported as MG-1032-owned until it lands, reader rows (FR-013); exit 0/1/2, under 30 s; add `regex-budget` to tests/governance/r8/repo_check_subcommands.txt (FR-004)
- [ ] T006 Register `governance.regex_budget` and `governance.regex_budget_negative` in tests/governance/regex_budget/regex_budget.cmake

## Phase 3: User Story 1 - Checks read text with plain named steps (P1)

**Independent test**: each converted check's planted outputs are byte-identical before and after; no use outside the allowlist.

- [ ] T007 [US1] For each tools/ file with uses (largest first): record planted outputs, including inputs where plain steps could differ (empty, trailing separator, mixed case), convert to `mg::text`, rerun, append to evidence/conversions.tsv (FR-001, FR-005)
- [ ] T008 [US1] Same for tests/ helpers and harness code (not test data) (FR-001, FR-005)
- [ ] T009 [US1] Same for cmake/*.cmake: `string(FIND)`, `string(REPLACE)`, `foreach` filters instead of `MATCHES`/`REGEX`; capture uses may stay for T010 (research R3)

## Phase 4: User Story 2 - The few kept patterns are explained (P1)

**Independent test**: allowlist size reported, below baseline; each row has comment and example.

- [ ] T010 [US2] Write tools/repo_check/regex-allowlist.tsv (`size N`; `path<TAB>function<TAB>comment<TAB>example`) for every remaining use, each with a plain-English comment and an example it accepts (FR-003, FR-012)

## Phase 5: User Story 3 - docs/lab readers described in English (P2)

**Independent test**: every traced reader has a row; converted eng-support tools give identical output.

- [ ] T011 [US3] From MG-1006's committed reader list, add a header comment (what it reads, what fails) to each reader and one row in tools/repo_check/docs-lab-readers.md (FR-006, FR-013)
- [ ] T012 [US3] Convert the docs/lab-reading tools in docs/lab/eng-support/tools/ (per RP-227's table) to plain string methods; planted runs with `python -I` before and after into evidence/conversions.tsv (FR-007)
- [ ] T013 [US3] Allowlist the uses of eng-support tools that do not read docs/lab with comments starting `MG-1099:` and an example (FR-014)

## Phase 6: Polish

- [ ] T014 Record SC-001..SC-006 in evidence/README.md: uses outside the allowlist (0), allowlist size vs baseline, comment/example coverage, conversions identical, readers described, registration paths unchanged (sha256)
- [ ] T015 Targeted tests through the test pool: `governance.regex_budget`, `core.plain_text`, the governance-docs group and the tests of every converted area

## Dependencies

T001-T003 -> T004 -> T005-T006 -> US1 (T007-T009) -> US2 (T010) -> US3 (T011-T013) -> Polish. T011 can start after T005.

## Parallel examples

- T002 and T003; T007, T008 and T009 touch disjoint folders; T011 beside T012.

## Implementation strategy

MVP is the steps library, the check and the tools/ conversions. Then the allowlist with explanations; then the docs/lab readers and eng-support tools.
