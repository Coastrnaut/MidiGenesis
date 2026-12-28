# Implementation Plan: The paid test client books what the answering model costs

**Branch**: `feat/mg-5239-paid-client` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5239-mg-5239-paid-client-books-asked-price/spec.md`

## Summary

Five parts. (1) The paid client's send guard books by the shared rule of MG-4969 and MG-5240. (2) The key ring file gets a lock by its path; a session follows the file, and the panel and the commands hold it while they change it. (3) "Wait and try again" reserves at today's price. (4) `--preflight yes` needs a record, and one test runs every command
with every safe-looking option. (5) Without the money lock nothing is sent, and no key is read (ruling 466). (6) Ruling 469: the run stops after an answer from a dearer or unknown model; an amount that can't be booked on the key stands in the run's spend file until the next run books it; another share's spend file that can't be read stops the run.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: mg_core without Qt (key ring, pause, prices); Qt 6 for the paid client and the panel

**Storage**: the formats stay; the spend file gets two fields in the line about a request (`key`, `key_worst_usd`), two in the line about an answer (`price_unknown`, `key_missing_usd`) and two kinds of line (`key_missing`, `key_booked`)

**Testing**: new Qt-free check `core.key_ring_file`; new cases in `test_real_validation_budget`, `test_real_validation_authz`, `core.failover_policy_standalone`; the existing tests of the panel and of `studio keys`

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop application, command-line programs and a developer's test program

**Performance Goals**: a change of the key ring file adds one read and one lock, milliseconds beside a request of seconds

**Constraints**: offline; no request, resend or switch is added; no confirmation text changes; the ban on the paid client stays (FR-019); no price is added

**Scale/Scope**: 7 source files, 3 headers, the paid client's file, 1 new test file, 5 changed test files, 1 runbook page

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: the existing platform lock is used; no new platform code |
| II. Local-first, deterministic core | Pass: key ring and pause stay in mg_core without Qt |
| III. Modular engines, safe integrations | Pass: limits count enough; one more refusal, no new way to send |
| IV. Verified MIDI correctness | Pass: no musical data |
| V. Proportionate, honest verification | Pass: tests first, red run, planted faults only after the owner's yes |
| VI. No unsupported claims | Pass: what isn't known is booked high and marked |
| VII. Privacy | Pass: no key is written, shown or read more often; the new texts name no path and no key |
| Studio 2.0 durable composition and human control | Pass: the person's change counts from the next request |

After design: unchanged, no violation.

## Design

| Place | Change |
|---|---|
| `include/midigenesis/ai/key_ring.h`, `src/ai/keys/key_ring.cpp` | `holdKeyRing`; `KeyRingSession::followFile`; a step at the start of add, cap, clear, terms, remove, reserve, settle and credit used up: hold, compare (research.md R5), take over. A step that fails in reserve, settle or credit used up stops the session |
| `src/cli/studio/studio_keys.cpp` | `keys add`: the key is read from the person first, then the file is held, the rules are asked again on the fresh list, the secret stored, the file saved. `caps` and `import`: held from reading to saving. `remove` and `terms`: the session follows the file. A dry run holds nothing |
| `src/gui/keys_panel.cpp` | the same for adding, removing and the limit. The question about removing is asked before the file is held |
| `include/midigenesis/workspace/provider_pause.h`, `src/workspace/provider_pause.cpp` | `PauseResolution::prices`; the amount of FR-012; `ws.pause.price`; the retained tokens are taken over (research.md R6) |
| `tests/tools/real_validation.cpp`, `driverPrices` | every confirmed Claude price without a prompt limit, and the asked model's (research.md R1) |
| `include/midigenesis/ai/budget.h`, `src/ai/keys/budget.cpp` | `bookAnswer`: the table of FR-001 once, for the key ring and the paid client (research.md R1) |
| `src/ai/keys/key_ring.cpp`, `KeyRolloverProvider::send` and `settle` | books by `bookAnswer`; `setExtraRecord` is called before and after the file is changed when the cost is above the reservation; the texts of a run (research.md R9) |
| `tests/tools/real_validation.cpp`, `WireGuard::send` | asks one new function `bookedFor(request, answer, worst)`, which calls `bookAnswer`; the amount goes to the spend file, the run total and the journal; `price_unknown` in the result line; after a dearer or unknown model the whole run is marked as stopped, and each later request is refused |
| the same, start of a run | `sharesGate`, after the lock for one key ring run and before the first key: reads every spend file of another share beside the key ring file, then books missing amounts |
| the same, limit over all shares and dry run | a file that can't be read or holds a damaged line refuses instead of counting as 0 |
| the same, `journalSettle` | gets the booked amount and the mark "free"; 0 only as research.md R2 says |
| the same, `ensureRing` | the session follows the ledger file; the notice that the session stopped marks the record as failed, so the run ends with exit 3 |
| the same, `authorizationGate` | `--preflight yes` without practice answers needs a Claude record; it wins over a dry run, a local provider, `--claude no` and giving up |
| the same, `SpendLock` | says whether it holds the lock; every use asks. New step `spendLockGate` right after `authorizationGate`, which says whether the command line may use Claude. `RingRunLock` tells "busy" from "couldn't be made" (research.md R8) |
| the same, test part | the probe can answer as another model, without a name, or with one good count, and can run through a key ring |
| `docs/lab/engineering/runs/cli-backend-runbook.md` | its key check line needs `--authorization` |

Unchanged on purpose: the studio's session and project limits (`BudgetGuardedProvider`, `PersistentBudgetProvider`: MG-5240's rule), `compareSpendRecords`, the order in `removeKey` (MG-4683), every price.

## Order and overlap

1. MG-5240 is merged first. MG-4683 (another branch) changes the order in `removeKey`: whoever comes second merges that function by hand.
2. Each part has two commits: tests with the declarations they need, then the change. So a red run is possible for each part.
3. Until gate 10 has ended: writing only. Then the syntax check. The first build waits for the lead's word.

## Existing tests that change

- `test_real_validation_authz`, `switchesTakeYesOrNoOnly`: `--preflight yes` on `resume` and `resolve` ends with 3 (record missing) instead of 2 (share missing).
- Nothing else is expected. A test that lowers amounts in a key ring file under a living session would turn red; none was found.

## Project Structure

### Documentation (this feature)

```text
specs/5239-mg-5239-paid-client-books-asked-price/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/booking-and-refusals.md
└── checklists/requirements.md, money.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/key_ring.h, include/midigenesis/workspace/provider_pause.h
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp
src/ai/keys/key_ring.cpp, src/workspace/provider_pause.cpp
src/cli/studio/studio_keys.cpp, src/gui/keys_panel.cpp
tests/tools/real_validation.cpp, real_validation.h
tests/ai/multikey/key_ring_file_check.cpp                       (new)
tests/qt/test_real_validation_budget.cpp, test_real_validation_authz.cpp
tests/core_standalone/failover_policy_check.cpp, tests/workspace_qt/test_provider_budget_sqlite.cpp
tests/cli/studio/keys/key_ring_busy_check.cpp                    (new)
tests/cli/studio/keys/test_keys_panel.cpp
docs/lab/engineering/runs/cli-backend-runbook.md
```

**Structure Decision**: existing single project; no new library or module.

## Complexity Tracking

No violation to justify.
