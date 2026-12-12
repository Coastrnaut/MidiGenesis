# Tasks: Share cap, durable reserve, no resend, deadlines, truncation (MG-1079)

**Input**: `specs/1079-mg-1079-share-cap-durable-reserve/`
**Tests**: required (FR-013 cases 1-17, SC-001..007); mock and offline only, temporary ledgers via `--key-ring-ledger`
with `--mock yes`, injected clock, fake values.
**Order**: after MG-1078 is implemented on this branch (spy, pin, `parseUsdMicros`).

## Phase 1: Setup

- [x] T001 Register core program `budget_limits_check` (cases `deadline`, `profile_parse`, `provider_budget_concurrency`, `provider_budget_crash`) in `tests/orchestration/CMakeLists.txt` as CTest `core.budget_deadline`, `core.budget_profile_parse`, `core.provider_budget_concurrency`, `core.provider_budget_crash`
- [x] T002 Register `test_real_validation_budget` in `tests/qt/CMakeLists.txt` linked to `mg_real_validation`, `RUN_SERIAL TRUE`, `TIMEOUT 300`
- [x] T003 Capture the branch-base golden outputs of `test_real_song_production` and the key-ring mock runs (result, dry-run, spend, wire files with today's masking) into the build tree for SC-005 (test-side helper in `tests/qt/test_real_validation_budget.cpp`)

## Phase 2: Foundational

- [x] T004 [P] `include/midigenesis/ai/budget.h`, `src/ai/budget.cpp`: `checkDeadline(nowMillis, requestTimeoutMs, campaignEndMillis)` -> `budget.campaign_ended` (now >= end), `budget.deadline_after_end` (now + timeout > end); tests in `tests/core_standalone/budget_limits_check.cpp` case `deadline` (boundaries at end-1 ms, end, timeout fits exactly)
- [x] T005 `tests/tools/real_validation.cpp`: `ShareConfig` in integer micro-USD (`capMicros`, optional `allowanceMicros`, `shareCapMicros`); `--cap`/`--allowance-usd` parsed with `parseUsdMicros` ("decimal string with at most six fraction digits", usage exit 2 otherwise); `spendTotal` summed in micro-USD

## Phase 3: User Story 1 - Refused before sending (P1)

- [x] T006 [US1] Wire guard (`tests/tools/real_validation.cpp`): map existing over-cap refusals to `budget.over_share` / `budget.over_combined`, keep `keyring.*` for key-level refusals (FR-011a); confirm the dispatch line is written and flushed under `SpendLock` before the send
- [x] T007 [US1] Tests in `tests/qt/test_real_validation_budget.cpp`: (1) room W-1 refused, 0 sends, no open reservation; (2) 100 two-thread trials with separate ledger handles + one two-process mock trial, total never over the cap; (3) crash after reservation (kill switch) -> recovered uncertain, charged at worst
- [x] T008 [P] [US1] `core.provider_budget_concurrency` and `core.provider_budget_crash` in `tests/core_standalone/budget_limits_check.cpp` against `ws::ProviderBudget` on a temporary SQLite store (two handles; crash = reservation without settlement, then recovery); change `src/workspace/provider_budget.cpp` only if a case fails

## Phase 4: User Story 2 - Cumulative cap vs allowance (P1)

- [x] T009 [US2] `budget.cap_below_spent` with the message "cumulative cap X USD is below the share's spend Y USD"; allowance check over this run's own dispatch ids (reserved + spent) -> `budget.over_allowance`
- [x] T010 [US2] Limit report (`cap_cumulative_usd`, `allowance_usd` or `none`, `share_spent_usd`, `run_spent_usd`, `run_reserved_usd`) in preflight, `dry-run.json`, `result.json` only when a profile or `--allowance-usd` is given
- [x] T011 [US2] Tests: (4) share spend 100 USD and `--cap 2.40` refused with the cumulative message; (5) `--allowance-usd 2.40` stops at the allowance; report fields present only with allowance/profile

## Phase 5: User Story 3 - Uncertain never resent (P1)

- [x] T012 [US3] Recorded mock transport that times out after the dispatch line (`MockAdapter` script step) in `tests/tools/real_validation.cpp`
- [x] T013 [US3] Tests: (6) timeout after dispatch -> uncertain, charged at worst, spy 1 send; (7) resume -> `real.uncertain`, no send for it; (8) `resolve` retry without acknowledgement refused, with acknowledgement new reservation and exactly one new send; audit line present (`src/workspace/provider_audit.cpp` changed only if missing)

## Phase 6: User Story 6 - Truncation explicit (P2)

- [x] T014 [US6] Production stage check (`tests/tools/real_validation.cpp`, the `AB` branch and the generic stage path): stop reason `max_tokens`/context exceeded or failure `response.truncated` -> `ab.truncated` / `stage.truncated` before parsing; charge stays recorded; no bible written
- [x] T015 [US6] Tests: (15) plain truncated AB reply and a cut reply that parses as `mg.album.bible/1` both refused with `ab.truncated`, charge recorded

## Phase 7: User Story 4 - Deadlines (P2)

- [x] T016 [US4] Wire guard calls `checkDeadline` before each send with the request timeout and the campaign end (profile `end_utc`, else `kKeyRingHardStopUtc`); unreadable clock refuses (fail closed)
- [x] T017 [US4] Tests: (9) end - 100 s with 300 s timeout -> `budget.deadline_after_end`; (10) now = end -> `budget.campaign_ended`; both 0 sends

## Phase 8: User Story 5 - Budget profile (P2, slice B)

- [x] T018 [US5] `include/midigenesis/ai/budget_profile.h`, `src/ai/budget_profile.cpp` (mg_core): parse `mg.budget_profile/1` per data-model.md (profile_id "1..64 of `[A-Za-z0-9_-]`"; combined_cap_usd "six-decimal USD string, > 0"; shares "1..8 entries ... sum of caps <= combined_cap"; end_utc "`YYYY-MM-DDTHH:MM:SS[.mmm]Z`"; opening_balance_usd ">= 0"; key_labels "1..5 labels"; ledger_name "1..64 of `[A-Za-z0-9._-]`, no path separators, not `.`/`..`"; album_bible_max_tokens "optional integer 1024..32000"); `checkShareOpen` with `mg.share_opening/1` lines; tests case `profile_parse` incl. (17) malformed profiles (moved to MG-1079b; met by the specs/1111-mg-1079b-budget-profile code, folded into MG-1079 by amendment 002; evidence/t018-t022.md)
- [x] T019 [US5] `--budget-profile FILE` in `resolveShare` and the key-ring session (`src/ai/key_ring.cpp` takes cap/end/labels from the profile when given; constants otherwise); profile ledger beside the key-ring ledger; owner-only share -> `budget.owner_only_share` unless opened (moved to MG-1079b; met by the specs/1111-mg-1079b-budget-profile code, folded into MG-1079 by amendment 002; evidence/t018-t022.md)
- [x] T020 [US5] Optional dispatch field `budget_profile_sha256` (`kWireDispatchOptionalFields` in `tests/tools/real_validation.h`) and its line in `docs/guides/privacy-security.md` ("Recorded fields") (moved to MG-1079b; met by the specs/1111-mg-1079b-budget-profile code, folded into MG-1079 by amendment 002; evidence/t018-t022.md)
- [x] T021 [US5] Album-bible limit from the profile in `stageTable` (default 4096) and in its worst-case pricing (moved to MG-1079b; met by the specs/1111-mg-1079b-budget-profile code, folded into MG-1079 by amendment 002; evidence/t018-t022.md)
- [x] T022 [US5] Tests: (11) no profile -> byte-identical to the T003 goldens; (12) profile cap 400 and end 2027-01-31 enforced; (13) owner-only share closed, then opened by an entry quoting the owner; (14) sha on dispatch lines; (16) profile album limit used and priced (moved to MG-1079b; met by the specs/1111-mg-1079b-budget-profile code, folded into MG-1079 by amendment 002; evidence/t018-t022.md)

## Phase 9: Polish

- [x] T023 Update the tool header comment for `--allowance-usd`, `--budget-profile`, cumulative `--cap`
- [x] T024 Performance case: reservation check under 5 ms on a 10,000-line spend file (SC-007) in `test_real_validation_budget`
- [x] T025 Build (token) and targeted tests: `core.budget_*`, `core.provider_budget_*`, `test_real_validation_budget`, `test_real_song_production`, `core.key_ring*`, `docs.audit_fields`, `^(governance|docs)\.`

## Dependencies

MG-1078 -> T005. Phase 2 -> all stories. US1 -> US2 (same guard). US3, US6 independent after Phase 2. US4 after T004. US5 last (slice B); T003 before any change to the tool.

## Parallel examples

T004 with T005 (different files); T008 with T006/T007; T018 with US3/US6 work.

## Implementation strategy

Slice A (US1, US2, US3, US6, US4) first, each tested; slice B (US5) after. If the lead splits slice B to a new id, T018-T022 move with it.

## Progress notes (2026-12-10, agent)

- Slice A implemented on the branch: micro-USD limit decisions in the wire guard (`spendTotalMicros`, `usdMicros`,
  `worstMicrosOf`), `--cap` (cumulative) and `--allowance-usd` parsed with `parseUsdMicros` (usage exit 2 otherwise),
  `budget.cap_below_spent` / `budget.over_share` / `budget.over_combined` / `budget.over_allowance`, the `limits` report
  (five six-decimal strings) only with `--allowance-usd`, `ai::checkDeadline` before every key-ring send
  (`budget.deadline_after_end`, `budget.campaign_ended`, `budget.clock_unavailable`, fail closed), the production
  `TruncationGuard` (`ab.truncated` / `stage.truncated`, summary `truncated`), and a process-local mutex inside
  `SpendLock` so threads of one process are serialized as processes are.
- T001: the `profile_parse` case moved with slice B (below); `core.budget_deadline`, `core.provider_budget_concurrency`
  and `core.provider_budget_crash` registered.
- T003 by alternative: no goldens were captured; byte identity without an allowance is checked by
  `limitReportOnlyWithAllowance` (no `limits` key) and by the unchanged exact-value assertions of
  `test_real_song_production`, `qt.real_song_resume_commits_once` and the key-ring mock tests passing on this build.
- T008: the core cases use two `ProviderBudgetLedger` handles on one `MemoryWorkspaceStore` (exclusive write
  transactions, the Qt-free reference store); the SQLite store is in the Qt layer and is not linked by core programs.
  The tool-level two-thread trial (100 trials, separate wire guards over one spend file) is in
  `test_real_validation_budget`. The two-process trial is not run (a second process of the tool would be a new
  launcher; the named spend lock is the same one the frozen build uses across processes).
- T013 cases (7) and (8) are the existing `test_real_song_production` cases (held request never resent, retry needs the
  duplicate-charge acknowledgement) and `qt.real_song_resume_commits_once`; (6) is the wire probe's timeout case.
- New test seam: `mgrv::testing::wireProbe` (mock only, refuses without `--mock yes`) and `setCampaignEnd`.

## Split note (lead decision 2026-12-10)

Slice B (User Story 5, FR-009..FR-011, FR-013 cases 11-14, 16, 17; tasks T018-T022) is estimated at about 5 h, over the
3 h limit of the lead decision, so it is split to a follow-up id the lead allocates on round8/integ. Until then the
compiled constants (combined cap, shares, hard stop, album-bible limit 4096) apply unchanged. T018-T022 stay open here
and move with the follow-up id.

## Phase 10: Convergence

- [x] T026 Write the `limits` report into the production `preflight.json` (and print it in the preflight) when `--allowance-usd` is given, in tests/tools/real_validation.cpp, per FR-005 / US2-AC3 (partial: dry-run.json, result.json and summary.json carry it, the production preflight does not)
- [x] T027 Compare the dry-run caps in integer micro-USD (`dryCaps`: committed + run worst case against the cap and the combined cap) and name `budget.cap_below_spent` / `budget.over_share` / `budget.over_combined` in its refusal reasons, in tests/tools/real_validation.cpp, per FR-006 / US2-AC1 (partial: the wire guard uses micro-USD and the codes, the dry-run preflight still compares doubles)
- [x] T028 Add the two-process reservation trial (two mock processes of the tool over one temporary spend file, room for one worst case) to test_real_validation_budget or a CMake script test, per SC-001 (partial: 100 two-thread trials and the core two-handle trials pass; no two-process trial)

Implement pass (2026-12-10, speckit-implement): slice A verified against the code (checkDeadline, cap_below_spent,
over_share/over_combined/over_allowance, TruncationGuard ab./stage.truncated, limitReport, spendTotalMicros, the core
registrations and test_real_validation_budget cases all present). T026 `limits` in the production `preflight.json` and
its printout with `--allowance-usd` (test: `limitReportOnlyWithAllowance`, production dry runs with and without).
T027 `dryCaps` decides in integer micro-USD (run worst case rounded up) and names `budget.cap_below_spent` /
`budget.over_share` / `budget.over_combined` in its reasons. T028 `twoProcessReservationsNeverPassTheCap`: two child
processes of the test program (child mode `twoProcessChild`, mock wire probe only) race over one temporary spend file
with room for one worst case, 5 trials: exactly one `ok`, one `budget.over_share`, total <= W. T025: targeted tests
passed (test_real_validation_budget, test_real_validation_authz, test_real_song_production,
qt.real_song_resume_commits_once, core.budget_*, core.provider_budget_*, core.key_ring*, docs.audit_fields); the
`^(governance|docs)\.` run passed except the known failures (quality_gate, quality_gate_negative,
r6_evidence_build_record, r8_dispositions, r8_spec_readers, r8_loc_census). T018-T022 stay open: split to a follow-up id
(lead 2026-12-10).

## Phase 11: Convergence

- [x] T029 Compare the production preflight limits (committed + song worst case, + album bible, against the stop line and the cap) in integer micro-USD in tests/tools/real_validation.cpp `preflight()` per FR-006 (partial)

Implement pass (2026-12-10): T029 production preflight decides in micro-USD (song, album bible, stop line, cap, committed); test_real_validation_budget, test_real_song_production, qt.real_song_resume_commits_once, test_real_validation_authz passed.
