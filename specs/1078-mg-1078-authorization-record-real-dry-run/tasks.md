# Tasks: Authorization record and real dry-run (MG-1078)

**Input**: `specs/1078-mg-1078-authorization-record-real-dry-run/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (spec FR-013, SC-001..006); all mock, offline, fake values, injected clock.
**Gate on implement**: do not start Phase 2 until the lead reports MG-1043 converged and it is merged into the branch.

## Phase 1: Setup

- [x] T001 Merge the converged MG-1043 branch (`origin/round8/mg-1042-1110-expkit`) into `round8/mg-1078-1101-paidroute`, resolve in one go and commit at once
- [x] T002 Register the new core test program `auth_record_check` (cases `parse`, `check`, `consent_table`) in `tests/orchestration/CMakeLists.txt` as CTest `core.auth_record_parse`, `core.auth_record_check`, `core.consent_policy_table` (PASS_REGULAR_EXPRESSION `auth_record_check: OK`)
- [x] T003 Register `test_real_validation_authz` in `tests/qt/CMakeLists.txt` linked to `mg_real_validation`, `RUN_SERIAL TRUE`, `TIMEOUT 300`

## Phase 2: Foundational (blocks US2 and US4)

- [x] T004 Write `include/midigenesis/ai/authorization.h`: `AuthorizationRecord`, `AuthorizationRequest`, `AuthorizationVerdict`, `parseAuthorization(std::string_view)`, `checkAuthorization(record, request, std::optional<std::int64_t> nowUtcMillis, std::int64_t shareCapMicros)`, `parseUtcTimestamp`, `parseUsdMicros`; Qt-free
- [x] T005 Implement `src/ai/authorization.cpp` (add to the mg_core source list): file "<= 64 KiB, valid UTF-8, one JSON object, no duplicate keys" via `Json::parseStrict`; fields exactly as data-model.md ("1..64 of `[A-Za-z0-9_-]`", "`paid` or `local_model`", "`claude` (mode paid) or `local` (mode local_model)", "1..128 printable ASCII", "`research`/`engineering` for paid, `none` for local_model", "decimal, <= 6 fraction digits; > 0 for paid, `0` for local_model", commands "non-empty ... no duplicates", "`YYYY-MM-DDTHH:MM:SS[.mmm]Z`, not_before < not_after", approved_by "1..64 characters", approval_quote "1..2000 characters"); codes in the contract order incl. `auth.clock_unavailable`; messages never contain the quote
- [x] T006 [P] Tests first in `tests/core_standalone/auth_record_check.cpp` case `parse`: valid record; > 64 KiB; invalid UTF-8; not an object; duplicate key; integer where string; bad timestamp forms (offset, local, missing Z); 7 fraction digits; unknown field; each missing field
- [x] T007 [P] Case `check` in the same file: mismatch on mode, provider, model, share, command; expired; not yet valid (injected clock); clock unavailable; cap equal to share accepted; cap one micro-USD above refused `auth.over_share`; quote absent from every message
- [x] T008 [P] Case `consent_table` in the same file: `consentRequired` for every `ProviderKind` x `ProviderAction` x remote x loopback policy, plus an out-of-range kind failing closed (`src/ai/consent_policy.cpp` unchanged except a comment naming the test)

## Phase 3: User Story 1 - A dry run sends nothing (P1)

**Independent test**: `test_real_validation_authz` cases `dryrun_fullsong`, `dryrun_offline`, `dryrun_existing`, `planted_send`.

- [x] T009 [US1] Add `TransportSpy` (chain_builds, adapter_sends, transport_attempts, host_lookups, network_objects) to `tests/tools/real_validation.cpp`, reset at the start of `mgrv::run`, counting in `ChainBuilder::build`, the wire guard send and `MockAdapter::send`, and `qt::transportCounters()` deltas; declare `mgrv::transportSpy()` and `mgrv::testing::plantDryRunSend(bool)` in `tests/tools/real_validation.h`
- [x] T010 [US1] In `tests/tools/real_validation.cpp` `cmdFullSong`: read `--dry-run` with `strictYesNo`; on yes, after the offline reference and window selection and before the workspace store, checkpoint, `ChainBuilder::init` and `makeWire`, price each provider window (`o.inputTokenEstimate`, `--max-tokens`, price table) and call `finishDryRun` (offline variant: zero windows, 0 USD, exit 0)
- [x] T011 [US1] Write `transport_spy` into `dry-run.json` (in `finishDryRun`) and into `result.json` of every command; in a dry run a non-zero count exits 3 with `real.dry_run_send`
- [x] T012 [US1] Implement the planted send (C++ switch only): the fullsong dry run sends one request to a mock adapter when the switch is on
- [x] T013 [US1] Tests in `tests/qt/test_real_validation_authz.cpp`: synthetic fullsong dry run (mock) has 0 counts, one `worst_usd` per provider window plus `run_worst_usd`, and no spend file, key-ring ledger, opening-balance file, checkpoint or wire log in out/work; offline variant 0 windows; bench/aisong/production dry runs 0 counts; planted send gives adapter_sends 1 and exit 3 `real.dry_run_send`

## Phase 4: User Story 2 - Authorization record (P1)

**Independent test**: `test_real_validation_authz` case `records` (9 invalid planted records, 1 valid).

- [x] T014 [US2] In `mgrv::run` (`tests/tools/real_validation.cpp`), after option checks and before `resolveShare`/`RingRunLock`: read `--authorization`, decide whether a record is required (non-mock, non-dry-run, non-offline, non-preflight run of fullsong, bench, aisong, production, resume, resolve-with-retry, connect; mock with `--require-authorization yes`), validate with `checkAuthorization` (system UTC clock in real runs, injectable clock for tests), exit 3 with the code on refusal and write a refusal record
- [x] T015 [US2] Effective cap = min(record cap, `--cap`, share) in exact micro-USD; record `authorization` {id, sha256 of file bytes, verdict, code, field} in `result.json` and `dry-run.json`; never copy `approval_quote` into the wire log
- [x] T016 [US2] Tests in `tests/qt/test_real_validation_authz.cpp`: missing, malformed, unknown field, missing field, wrong provider, wrong command, expired, not yet valid, over share -> expected codes and 0 adapter sends; valid record -> accepted, id and sha256 in result.json; mock without `--require-authorization` needs no record; record with `--dry-run yes` is validated and reported, nothing sent

## Phase 5: User Story 4 - No cloud fallback, no provider swap (P1)

**Independent test**: `test_real_validation_authz` cases `local_no_fallback`, `consent_denied`, `swap`.

- [x] T017 [US4] Add a `ProviderPin` wrapper in `tests/tools/real_validation.cpp` around every chain the tool builds (real and mock): a request whose provider kind or model differs from the command line (and record) is refused before transport with `auth.provider_swap`
- [x] T018 [US4] Consent: map a `Denied` grant of the destination (`src/qt/consent.cpp` `ConsentStore::grantFor`) to `consent.denied` in the tool before any adapter is built; mock tests use a temporary consent settings file
- [x] T019 [US4] Tests: local mock adapter failing every request -> 0 cloud adapter builds and the local failure code in the result; denied consent -> exit 3 `consent.denied`, 0 builds; planted model swap -> `auth.provider_swap`, 0 sends of the swapped request

## Phase 6: User Story 3 - Unknown option names refused (P2)

**Independent test**: `test_real_validation_authz` case `options`.

- [x] T020 [US3] One option table in `tests/tools/real_validation.cpp` (common names from contracts/cli.md + per-command names); `mgrv::run` refuses unknown names (`real.unknown_option`, exit 2) and repeated names (`real.duplicate_option`, exit 2) before anything else
- [x] T021 [US3] Tests: one unknown name per command (8 of 8), `--pin-model` on fullsong, a repeated name; exit 2, 0 counts, no file in out; plus a table-completeness test that every `a.get/num/dbl` name used by a command is in its table row (source scan of `tests/tools/real_validation.cpp` by the test)

## Phase 7: Polish

- [x] T022 Update the tool's header comment (`tests/tools/real_validation.cpp`) for `--authorization`, `--require-authorization`, fullsong `--dry-run` and the option refusal; keep wire field lists unchanged (`docs.audit_fields`)
- [x] T023 `src/qt/transport_counters.cpp`: comment that the spy reads deltas (no behaviour change unless a reset is needed)
- [x] T024 Build (token) and run targeted tests: `core.auth_record_*`, `core.consent_policy_table`, `test_real_validation_authz`, `test_real_song_production`, `test_real_validation_connect` excluded if it needs the real Credential Manager (record why), `^(governance|docs)\.`; record results in the commit

## Dependencies

T001 -> all. Phase 2 -> US2, US4. US1 independent of Phase 2 except the shared test file. US3 last (touches `mgrv::run` beside US2's gate; same file, sequential). MG-1079, MG-1081, MG-1101 build on the spy and the pin.

## Parallel examples

T006, T007, T008 in parallel (one file, separate cases, written before T005 completes). T009 and T004 in parallel (different files).

## Implementation strategy

MVP = US1 (the dry-run defect, W01). Then US2 + US4 (the safety gate), then US3.

## Progress notes (2026-12-10, agent)

- Targeted tests through the test token on 6cd-built slot: core.auth_record_parse/check, core.consent_policy_table,
  test_real_validation_authz (7/7: fullsong dry run 0 spy counts, offline 0 windows, planted send exit 3
  real.dry_run_send, 7 refused records + auth.missing + clock unavailable + valid record reported, options),
  test_real_song_production, qt.real_song_resume_commits_once: 6/6 passed.
- T020 is done with one table of every option name (union); per-command rows (e.g. --pin-model refused on fullsong) are
  still open under T021.
- Open: T009/T011/T015 (transport_spy and authorization in result.json of every command), T013 (bench/aisong/production
  dry-run spy assertions), T016 paid-mode cases (over_share, provider mismatch), US4 T017-T019 (provider pin,
  consent.denied), T021-T024.

## Lead decisions (2026-12-10, reversible)

- Kit (MG-1043) adoption of the auth validator is deferred to MG-1044 or later (one writer per path).
- resolve: the conservative option is kept: a record is required only for resolve --retry yes; no automatic resend.
- US4 consent is an explicit --consent granted|denied (default granted: the authorization record is the owner's
  consent for the tool); denied stops a Claude run before any adapter; local runs never fall back to the cloud.

## Phase 8: Convergence

- [x] T025 Add the option-table completeness check: test_real_validation_authz reads tests/tools/real_validation.cpp (MG_SOURCE_DIR) and asserts every `a.get/num/dbl/v.count/strictYesNo` name is in the option table per US3 (partial)
- [x] T026 Restrict options per command (per-command rows, e.g. --pin-model refused on fullsong) in tests/tools/real_validation.cpp per US3/AC1 and contracts/cli.md (partial)
- [x] T027 Assert 0 spy counts for the bench and aisong dry runs (mock prompt file) in tests/qt/test_real_validation_authz.cpp per SC-001 (partial)
- [x] T028 Document `--consent granted|denied` and `--require-authorization` in specs/1078-mg-1078-authorization-record-real-dry-run/contracts/cli.md per US4 (unrequested: the consent switch was added to make consent.denied testable)

Converge notes (2026-12-10): T025 and T028 done; targeted tests 6/6 passed. T026 (per-command option rows) and T027
(bench/aisong dry-run spy assertions; the shared finishDryRun path already stamps and checks the spy for them) stay open
for a later converge pass; the one-table refusal already blocks every misspelled name.

Converge pass 2 (2026-12-10): T026 per-command option rows (`commonOptionNames` + one row per command, derived from the
commands' call graphs; `mgrv::optionNamesFor`; a name of another command is `real.unknown_option`, exit 2, e.g.
`--pin-model` on fullsong) and T027 (bench and aisong dry runs over a fake prompt file, Claude and local, 0 spy counts,
no wire log) done; T021 covered by `options` + `optionRowsPerCommand` (direct reads of every command body checked against
its row, the union check covers helpers).

## Phase 9: Convergence

- [x] T029 Add the planted over-share record (cap_usd above the share's cap, paid mode, mock key-ring ledger) to the tool-level records test in tests/qt/test_real_validation_authz.cpp, expecting `auth.over_share`, exit 3 and 0 spy counts per SC-003 (partial: covered in core.auth_record_check, not yet through the tool)
- [x] T030 Add a mock fullsong run whose local provider fails (scripted local mock) and assert 0 Claude chain builds and 0 cloud adapter sends in tests/qt/test_real_validation_authz.cpp per SC-005 / FR-010 (partial: the consent-denied and pin paths are tested, the failing-local no-fallback path is not)

Implement pass (2026-12-10): T029 `overShareRecordThroughTool` (paid record 500.000001 USD on the research share, auth.over_share on cap_usd, exit 3, spy 0, no spend file). T030 `failingLocalNeverFallsBackToClaude`: a mock fullsong now builds its chains over the scripted adapters (`--mock-script ok|local_fail`, fullsong row), the spy counts the Claude share (`cloudChainBuilds`, `cloudAdapterSends`, not written to the records); the failing local run asks the local mock, 0 Claude builds, 0 cloud sends, 0 transport attempts. Targeted tests 4/4 passed (test_real_validation_authz, test_real_validation_budget, core.auth_record_*).

## Phase 10: Convergence

- [x] T031 Assert 0 network objects in the failing-local fullsong case of tests/qt/test_real_validation_authz.cpp so every transport counter is checked per SC-006 (partial)

Implement pass (2026-12-10): T031 network objects asserted 0 in the failing-local case; test_real_validation_authz passed.

## Phase 11: Convergence

- [x] T032 Document the test-only `fullsong --mock-script ok|local_fail` switch (mock runs only, scripted adapters, never a transport) in specs/1078-mg-1078-authorization-record-real-dry-run/contracts/cli.md per T030 (unrequested)

Implement pass (2026-12-10): T032 documented in contracts/cli.md (documentation only, no build).
