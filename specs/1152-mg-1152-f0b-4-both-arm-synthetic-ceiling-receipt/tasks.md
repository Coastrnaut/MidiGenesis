---

description: "Task list for MG-1152 F0b-4 both-arm synthetic ceiling receipt"
---

# Tasks: F0b-4 both-arm synthetic ceiling receipt (MG-1152)

**Input**: Design documents from `specs/1152-mg-1152-f0b-4-both-arm-synthetic-ceiling-receipt/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md. Implement starts only
after MG-1127, MG-1133, MG-1144, MG-1145 and MG-1147 are reported done (plan, Dependencies and order).

**Tests**: requested by the spec (FR-010, SC-001..SC-004). Tests are written first and fail before the code exists
(constitution V). All tests are mock only: 0 real sends, no key file, no provider.

**Guards for every task**: no paid or provider command; never read a key file; never touch the frozen bin-root, the
freeze worktree, the reserve-build binaries or the MidiGenesis-out run folders; prune out/r6-holdout from any search;
builds and ctest only through the build token at below-normal priority, never in a quiet window.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Create the fixture folder tests/evidence/f0b4/ and start tests/evidence/f0b4/f0b4_receipt_test.cmake with a
  header comment naming MG-1152 and stating that every file in the folder is a planted test input, never a research
  domain
- [ ] T002 [P] Add planted path scripts `mg.f0b4.path/1` in tests/evidence/f0b4/scripts/: `gen-done.json`,
  `gen-ceiling-mid.json`, `gen-ceiling-first.json`, `gen-other-g4.json`, and the same four for `pplus-*`; each declares
  `arm`, `brief` (an MG-1133 dev F16 brief id) and scripted mock turns only, no prices and no token counts
  (data-model, Path script)
- [ ] T003 [P] Add a planted dated price table and a planted census in tests/evidence/f0b4/price-table.json and a
  census generated at test time by `mg_real_run real_validation gen-census` (MG-1145) into the test's temporary folder
  (stated in the driver's header comment)

## Phase 2: Foundational (blocks all stories)

- [ ] T004 Add the `f0b4-path` subcommand to the `real_validation` dispatcher in tests/tools/real_validation.cpp per
  contracts/f0b4-path-cli.md: options `--mock yes`, `--arm gen|pplus`, `--path-id`, `--script`,
  `--song-cap-micro-usd`, `--price-table`; refuse without `--mock yes` (exit 7, `f0b4.mock_required`); any key,
  authorization, ledger, spend or provider option is usage (exit 2); reset the transport spy at start; never a mode of
  `fullsong`
- [ ] T005 In tests/tools/real_validation.cpp make `f0b4-path` play the script through the arm's scripted mock (MG-1147
  GEN mock for `gen`, MG-1144 P+ mock and shared validator for `pplus`) with the MG-1127 per-song cap check before each
  request: booked worst case so far plus this request's worst case versus N; over N ends `ceiling` without passing the
  request to the mock (a first request over N is `ceiling`); other ends carry their code (`answer_invalid`,
  `script_exhausted`, G2/G4 codes); print one canonical JSON line `mg.f0b4.path-result/1` with `label` "mock",
  `end` one of `ceiling|done|other`, `requests`, `booked_worst_micro_usd`, `next_worst_micro_usd`, `spy_sends`;
  write no file
- [ ] T006 Written together with T004-T005 and failing without them (constitution V): register `qt.real_f0b4_path_mock` in tests/qt/CMakeLists.txt (inside the existing real-run test block, so it
  exists only when `mg_real_run` is built) with a driver tests/qt/real_f0b4_path_mock.cmake running the four `gen-*`
  and four `pplus-*` scripts and asserting the expected `end`, `spy_sends` 0 and exit 0, plus the no-`--mock yes`
  refusal (exit 7) and a key-option usage error (exit 2)
- [ ] T007 Create tools/evidence/f0b4_receipt.h and tools/evidence/f0b4_receipt.cpp (declarations, option parsing per
  contracts/f0b4-receipt-cli.md: `--mock` flag required else exit 2 `f0b4.mock_required`; `--ceiling-micro-usd`
  positive integer else exit 2 `f0b4.ceiling_format`; required `--domain`, `--price-table`, `--study-binary`,
  `--census`, `--out`; repeatable `--protected-root`; optional `--quiet-marker`, `--now-utc`) and add the file to
  `mg_evidence_lib` in tools/evidence/CMakeLists.txt
- [ ] T008 Register the command `f0b4-receipt` (schema `mg.evidence.f0b4-receipt/1`, summary line, usage, value, list
  and flag option sets) in tools/evidence/commands.cpp

## Phase 3: User Story 1 - One receipt shows both arms at one ceiling, with no money spent (P1) MVP

**Goal**: one run over a 40 + 40 planted domain writes a mock receipt with per-arm counts and spy 0.

**Independent test**: `evidence.r8_f0b4_receipt` case `pass_4_4` exits 0, `spy_sends_total` 0, receipt counts add up.

- [ ] T009 [US1] Write the CTest driver tests/evidence/f0b4/f0b4_receipt_test.cmake: create a temporary git repository,
  copy planted scripts, generate a domain `mg.f0b4.domain/1` with 40 `gen` and 40 `pplus` entries (ids `g01..g40`,
  `p01..p40`) choosing how many use the ceiling scripts and including one `*-other-g4` path per arm, commit it, then run `mg_evidence f0b4-receipt --mock` with
  `--now-utc`; case `pass_4_4` (4 ceiling stops per arm) expects exit 0 and the receipt fields of
  contracts/receipt-schema.md with `ceiling_stops + done + len(other_ends) == paths_run == 40`, `label` "mock",
  `spy_sends_total` 0 (the `g1` fields are asserted from US2 on); assert FR-011 by scanning the receipt bytes for
  no drive letter or leading `/` path, no user name from the environment, no `key`/`api` field and no provider name;
  assert FR-002 by running with a fresh temporary working folder and checking that after the run it holds no new file
  other than the receipt (no ledger, spend or journal file); register `evidence.r8_f0b4_receipt` in tests/evidence/CMakeLists.txt only when the
  `mg_real_run` target exists
- [ ] T010 [US1] Implement domain loading in tools/evidence/f0b4_receipt.cpp: `schema` exactly `mg.f0b4.domain/1`
  (else `f0b4.domain_schema`), `arms` exactly `gen` and `pplus`, ids `[a-z0-9-]` 1-64 chars unique per arm, scripts
  repo-relative; a script whose `arm` differs from its listing arm is refused (`f0b4.script_arm`); all refusals exit 7
  before any child runs
- [ ] T011 [US1] Implement the per-path child runs in tools/evidence/f0b4_receipt.cpp: for each arm then id (sorted),
  `runTimed({study-binary, "real_validation", "f0b4-path", "--mock", "yes", ...}, 120 s)`; parse the result line;
  timeout, nonzero exit, unreadable line or `label` not "mock" -> `f0b4.child_result`; `spy_sends` missing or not 0 ->
  `f0b4.spy_nonzero`; both exit 7 with no receipt (FR-002, edge cases)
- [ ] T012 [US1] Implement the receipt writer in tools/evidence/f0b4_receipt.cpp: canonical JSON via canonjson, fields
  per contracts/receipt-schema.md (`label` "mock", `feature`, `run_utc`, `ceiling_micro_usd`, `ceiling_source`
  "option", `price_table` sha256 and `date`, `study_binary` sha256, `census` sha256 and `study_binary_sha256`, `domain`
  record, per-arm counts and sorted `stopped_ids`, `spy_sends_total`); no absolute host path, user name, key material or
  provider identity (FR-011); write to a new file only
- [ ] T013 [US1] Add the census binding in tools/evidence/f0b4_receipt.cpp: the census's study-binary sha256 must equal
  the sha256 of `--study-binary`, else `f0b4.census_binary` (exit 7); add case `census_mismatch` to
  tests/evidence/f0b4/f0b4_receipt_test.cmake
- [ ] T014 [US1] Add case `deterministic` to tests/evidence/f0b4/f0b4_receipt_test.cmake: two runs to two new paths
  with different `--now-utc` give byte-equal receipts after removing `run_utc` (FR-008, SC-004)

## Phase 4: User Story 2 - The G1 rule is applied per arm (P1)

**Goal**: G1 pass only when each arm has at most 4 ceiling stops of 40.

**Independent test**: cases `fail_5_0` and `refuse_39` of `evidence.r8_f0b4_receipt`.

- [ ] T015 [US2] Add cases to tests/evidence/f0b4/f0b4_receipt_test.cmake: `fail_5_0` (5 `gen` stops, 0 `pplus`) expects
  exit 5, a receipt with `g1.verdict` "fail", `failing_arms` `[{arm: gen, ceiling_stops: 5}]` and diagnostic
  `f0b4.g1_fail` naming `gen`; `refuse_39` (39 `gen` paths) and `refuse_empty_arm` expect exit 7
  (`f0b4.denominator`, `f0b4.arm_empty`) and no receipt
- [ ] T016 [US2] Implement G1 in tools/evidence/f0b4_receipt.cpp: limit 4, per arm `g1` pass iff
  `ceiling_stops <= 4`, overall verdict pass iff both pass, `failing_arms` sorted by arm; exit 0 on pass, 5 on fail with
  the receipt written; denominator exactly 40 per arm else `f0b4.denominator` (exit 7) before any child runs

## Phase 5: User Story 3 - Domain and denominator are fixed before any price (P1)

**Goal**: only a committed, unmodified domain (and scripts) gives a receipt, and the receipt records the commit.

**Independent test**: cases `refuse_uncommitted` and `refuse_modified`; the `pass_4_4` receipt holds the domain commit.

- [ ] T017 [US3] Add cases to tests/evidence/f0b4/f0b4_receipt_test.cmake: `refuse_uncommitted` (domain never added),
  `refuse_modified` (domain edited after commit), `refuse_script_modified` (one script edited after commit) expect
  exit 7 (`f0b4.domain_uncommitted` / `f0b4.domain_modified`) and no receipt; `pass_4_4` checks `domain.commit` equals
  `git log -1 --format=%H -- <domain>` and `domain.blob` equals `git rev-parse HEAD:<domain>`
- [ ] T018 [US3] Implement the commit check in tools/evidence/f0b4_receipt.cpp with `runGit` (research R3): repository
  from `rev-parse --show-toplevel` in the domain's folder; `ls-files --error-unmatch`; `hash-object` equals
  `rev-parse HEAD:<path>`; `diff --quiet HEAD -- <path>`; record repo-relative path, sha256, blob, last commit id and
  `%cI` time; the same check for every script and the scale-reference source (scripts' path and blob listed)
- [ ] T019 [US3] Implement the scale reference in tools/evidence/f0b4_receipt.cpp (research R7): copy only the domain's
  declared `fields` from each record of the committed `source`, labelled by the record's `build` and `route`; a missing
  declared field -> `f0b4.scale_field` (exit 7); C comes only from `--ceiling-micro-usd`; add case `scale_reference`
  (fields copied and labelled) and `scale_field_missing` (exit 7) to tests/evidence/f0b4/f0b4_receipt_test.cmake

## Phase 6: Polish and cross-cutting guards

- [ ] T020 Implement the pre-run guards in tools/evidence/f0b4_receipt.cpp in the contract order: quiet marker present
  (default `<main checkout>/.claude/worktrees/build-tokens/quiet-window` from `git rev-parse --git-common-dir`, or
  the `--quiet-marker` test override) -> `f0b4.quiet_window`; any input or `--out` inside a protected root (weakly
  canonical; roots listed one per line in the marker file or the sibling `protected-roots.txt`, plus each
  `--protected-root`) ->
  `f0b4.protected_path`; existing `--out` -> `f0b4.out_exists`; all exit 7 before reading the domain
- [ ] T021 Add cases `refuse_quiet`, `refuse_protected`, `refuse_protected_file` (root listed only in a planted
  `protected-roots.txt` beside the `--quiet-marker` path, marker absent), `refuse_out_exists`, `usage_no_mock` (exit 2) and
  `usage_ceiling_fraction` (`--ceiling-micro-usd 1.5`, exit 2) to tests/evidence/f0b4/f0b4_receipt_test.cmake; each
  checks that no receipt file appears
- [ ] T022 [P] Add a `--help` line and the short text summary (per-arm counts and verdict) for `f0b4-receipt` in
  tools/evidence/f0b4_receipt.cpp, and confirm `governance.r7_evidence_no_qt` still passes (mg_evidence stays Qt-free)
- [ ] T023 Run the targeted tests through the build and test tokens (`ctest -R "^(evidence\.r8_f0b4_receipt|qt\.real_f0b4_path_mock)$"`,
  then `^(governance|docs)\.`, then the evidence and real-run suites) and record the results in the feature's notes;
  then run quickstart.md section 1

## Dependencies

- Phase 1 -> Phase 2 -> US1 -> US2 and US3 (both extend `f0b4_receipt.cpp` and the same test driver, so they run in
  sequence) -> Phase 6.
- T004-T006 (child) and T007-T008 (command shell) touch different files and can proceed in parallel.
- External: MG-1127 (cap check, price table), MG-1133 (F16 brief), MG-1144 (P+ mock), MG-1145 (census), MG-1147 (GEN
  mock) done before T004.

## Parallel examples

- T002 and T003 (different fixture files).
- T004-T006 in tests/tools and tests/qt beside T007-T008 in tools/evidence.

## Implementation strategy

MVP is US1 (T001-T014): the receipt over a planted domain with spy 0. US2 adds the G1 verdict and the denominator
refusal; US3 the commit provenance and scale reference; Phase 6 the quiet, protected-path and output guards. The real
F0b-4 receipt (quickstart section 2) is a lead step after this feature passes, never part of it.
