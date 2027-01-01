# Implementation Plan: What the operator sees of spend (MG-1338)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

**2026-12-31, before the build**: `ac01` runs `mg3080_audit_cost_check ac1` (it holds the mock run) and `ac05` runs `host`; the text below had
them the other way round. AC-2 is MG-4019. A held request is attributed by the `key` and `key_worst_usd` that its dispatch line names. The
AC-4 test runs in `mg_qt_tests`. See spec.md, Clarifications, session 2026-12-31.

- **AC-1, AC-5 (built by MG-3080)**: register the ledger names on the existing checks. `backlog.cap_0052.ac01_show_cost_accepted_output`
  runs `mg3080_audit_cost_check host` (the shipped studio host exports the MG-677 mock audit; the cost block must exist
  and the known total is 0 USD), registered in tests/cli/CMakeLists.txt beside `backlog.rr19_0014.ac01_host` (line 1477)
  with its own work folder. `backlog.cap_0052.ac05_show_cost_accepted_output` runs `mg3080_audit_cost_check ac1` (the
  per-cell answer key: known, upper bound with a ceiling, unbounded), registered in tests/privacy_provider.cmake. No code
  change.
- **AC-3**: `studio budget show` (`cmdBudgetShow`/`sessionJson`, src/cli/studio/studio_provider.cpp:657-718) lists
  sessions with usage and attempts but no roles. Role budgets that differ only in case or outer spaces are accepted by
  `ProviderBudgetLedger::setRoleBudget` (src/workspace/provider_budget.cpp:168-181 compares `r.role == role` exactly) and
  by the unique index (src/workspace/schema/0002_provider_budget.sql:27). A new pure function
  `duplicateRoleBudgets(roles)` (include/midigenesis/workspace/role_budget_diagnostics.h,
  src/workspace/role_budget_diagnostics.cpp) groups `roleBudgets(label)` results by folded key; `sessionJson` adds a
  `diagnostics` list with `studio.budget.duplicate_role` entries. Read-only; exit status unchanged.
- **AC-4**: `real_validation spend-total` (`cmdSpendTotal`, tests/tools/real_validation.cpp:9440-9530) prints each
  share's spent amount and, in JSON only, the aggregate `reserved_usd` from `spendPending` (real_validation.cpp:512); the
  key ring line gives its aggregate reserved. A new reader `heldShareReservations(spendFile)` in the same file lists each
  dispatch line without a result (id, `utc`, `worst_usd` as micro-USD through the existing `worstMicrosOf`, `role`,
  `provider`) and its resolution state from the share's journal (`spendFile + ".journal"`) through MG-1336's pure
  `journalRequestDetails()` (include/midigenesis/ai/budget_journal.h). The JSON gains `shares.<share>.held[]` and
  `key_ring.reserved_by_key[]`, `key_ring.held_attributed_micros`, `key_ring.unattributed_micros` /
  `overattributed_micros`; the text gains one line per held reservation. `spendPending` and the totals stay as they are.
- **AC-2 (proposed split)**: a read-only `factory song-cost --run DIR [--picks] [--json]` (`mg.factory.song_cost/1`)
  built on MG-1376's `acceptedCosts(runDir, usePicks)` (include/midigenesis/orchestration/factory_accepted_cost.h, not yet
  on main) plus the attempt records' `route_actual`, `started_at` and `ended_at` (src/ai/factory/factory_run.cpp:710,
  777-778): cost per attempted and per accepted song with denominators, latency distribution, local-compute attempts (`cli`, `mock`) kept.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: workspace (`include/midigenesis/workspace/provider_budget.h` `roleBudgets`), studio CLI
(`src/cli/studio/studio_provider.cpp`), the paid-run driver library `mg_real_validation` (tests/tools/real_validation.cpp,
Qt), MG-1336's `journalRequestDetails` (mg_core), and for the split MG-1376's `acceptedCosts` (orchestration) and the
factory batch CLI (`src/cli/factory_batch_cli.cpp`, `kBatch` at line 450)
**Storage**: none new; reads the song store, spend files, journals, the key-ring ledger and run folders
**Testing**: `backlog.cap_0052.ac01_show_cost_accepted_output` and `backlog.cap_0052.ac05_show_cost_accepted_output`
(aliases, existing program); `backlog.cap_0052.ac03_show_duplicate_role_budget_configura` (new program
`studio_budget_duplicate_role_check`, tests/cli/studio/provider/duplicate_role_check.cpp, registered in
tests/cli/studio/provider/provider.cmake beside `core.studio_budget_refused_proposals`, linked to `mg_studio_cli mg_core`);
`backlog.cap_0052.ac04_show_share_ring_reservation_separate` (new Qt test `test_real_validation_spend_held`,
tests/qt/test_real_validation_spend_held.cpp linked to `mg_real_validation`, registered in tests/qt/CMakeLists.txt with
`add_test(NAME backlog.cap_0052.ac04_show_share_ring_reservation_separate COMMAND test_real_validation_spend_held)`,
offscreen); split: `backlog.cap_0052.ac02_show_cost_valid_output` (new program `factory_song_cost_check`,
tests/core_standalone/factory_song_cost_check.cpp, tests/privacy_provider.cmake). Regression: `cli.r6_studio_provider*`,
`core.studio_budget_refused_proposals`, `test_real_validation_authz` (spend-total option table), `backlog.rr19_0014.*`
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI tools and MCP
**Performance Goals**: views read files once; no measurable change
**Constraints**: read-only views; no provider contact, no reservation, send, resend or switch; mg_core and workspace stay
Qt-free; labels, ids, dates, counts and amounts only; old files without dates or end times read by the old route
**Scale/Scope**: about 60 lines for AC-3, 120 for AC-4, registration lines for AC-1/AC-5; split AC-2 about 200 lines

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Offline deterministic core: the new workspace function is pure; the views read files. PASS
- III Safe optional integrations: nothing sends; resolution is named, never performed. PASS
- V Honest verification: planted inputs with answer keys; the built ACs keep their existing checks. PASS
- VI No unsupported claims: unknown costs stay "at least" or upper bounds; missing dates stay missing. PASS
- VII Privacy: no prompt, answer, key, e-mail or path in the new output. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1338-mg-1338-privacy-provider-spend-ledger-operator-present/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/spend-views.md
└── checklists/requirements.md, checklists/spend-views.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/role_budget_diagnostics.h   # DuplicateRoleGroup, duplicateRoleBudgets(), foldRoleKey()
src/workspace/role_budget_diagnostics.cpp                 # pure; globbed into the workspace module
src/cli/studio/studio_provider.cpp                        # sessionJson: "diagnostics" from roleBudgets + duplicateRoleBudgets;
                                                          # budget show schema text names the new field
tests/cli/studio/provider/duplicate_role_check.cpp        # AC-3 sub-cases: pair, no pair, planted skip
tests/cli/studio/provider/provider.cmake                  # AC-3 program and row
tests/tools/real_validation.cpp                           # heldShareReservations(), ring attribution, spend-total JSON/text
tests/qt/test_real_validation_spend_held.cpp              # AC-4 planted spend files, journals and ring ledger
tests/qt/CMakeLists.txt                                   # AC-4 target link and row
tests/cli/CMakeLists.txt                                  # AC-1 alias row beside rr19_0014.ac01_host
tests/privacy_provider.cmake                              # AC-5 alias row (and the split's AC-2 row)
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated (budget show field, spend-total fields)
# split (AC-2):
include/midigenesis/orchestration/factory_song_cost.h     # SongCostRow, SongCostView, songCostView(), songCostJson()
src/orchestration/factory_song_cost.cpp
src/cli/factory_batch_cli.cpp                             # row `song-cost`; kBatch gains "song-cost"
tests/core_standalone/factory_song_cost_check.cpp
```

**Structure Decision**: the duplicate rule is a pure workspace function so it is testable without the CLI and reusable
by any later view; the held-reservation reader lives beside `spendPending` in the driver, which owns the spend file
format; the split's view sits beside MG-1376's report in orchestration.

**Shared with**: src/cli/studio/studio_provider.cpp `sessionJson` with MG-1314 (adds `usage.billed`/`usage.booked`) and
MG-1375 (adds the `budget overruns` row): this plan adds only the `diagnostics` key, after `refused_proposals_total`.
tests/tools/real_validation.cpp with MG-1337 (`--spend-records`), MG-1374, MG-1375 and MG-1378 (`dryRequestBounds`,
`dry-compare`): this plan touches only `cmdSpendTotal` and adds `heldShareReservations`. MG-1336 owns
`journalRequestDetails` (read only here; AC-4 is built after MG-1336 is on main, no stand-in). Split: src/cli/factory_batch_cli.cpp `kBatch` with MG-1376 (`accepted-cost`) and MG-1378
(`song-usage`); MG-1376 owns `acceptedCosts` and `mg.factory.accepted_cost/1`, read unchanged. tests/privacy_provider.cmake
is the append-only row file of the spend-ledger siblings. No function, command, schema or test name of a sibling is reused.

## Splits

Estimated about 4.5 h with AC-2, over the 3 h rule. Proposed split (new id needed from the lead):

- **MG-1338 (this id)**: AC-1, AC-5 (aliases), AC-3, AC-4 (about 3 h; tasks T001-T011, T016-T018).
- **Split id (proposed "MG-1338 part 2")**: AC-2, the per-song cost view, after MG-1376 is on main (about 1.5 h; tasks
  T012-T015).

No GUI part.

## Complexity Tracking

None.
