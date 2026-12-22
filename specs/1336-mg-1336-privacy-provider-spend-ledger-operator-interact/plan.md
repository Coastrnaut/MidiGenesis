# Implementation Plan: Operator spend reconciliation of a paid run (MG-1336)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A paid lane books every request in its spend ledger, the append-only `mg.budget_journal/1` of
`include/midigenesis/ai/budget_journal.h` (one pot per lane; `reserve`, `dispatch`, `settle` and `opening` lines, see
`apply()` in src/ai/budget_journal.cpp). Its only read-out today, `BudgetJournal::readOut()` (budget_journal.cpp:725),
takes the journal lock, may write `<path>.quarantine` during `replay()` (budget_journal.cpp:255) and reduces each named
request to one amount and a refused flag, so it cannot tell a billed request from an unanswered one. This feature adds
one pure, lock-free and write-free core reader of the journal bytes, `journalRequestDetails()`, that returns every
request with its pot, state, amounts and times, and a new offline operator command `mg_evidence spend-reconcile`
(tools/evidence/spend_reconcile.cpp, built like `token-bound` in tools/evidence/token_bound.cpp). The command joins the
ledger with the MG-1153 usage file, a dated per-class tariff, the registered accounting policy, the operator's
provider-total file and an independent lane manifest, and writes one canonical report. All arithmetic is integer
micro-USD with checked additions, reusing `ceilCostMicros` and `Rational` (budget_journal.h:38-40). The reconcile logic
is a pure function in `mg_evidence_lib`, so the check program can compare it, and four planted faulty reconcilers kept in
test code, with an independent answer key.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core (`include/midigenesis/ai/budget_journal.h`, `src/ai/budget_journal.cpp`,
`midigenesis/core/json.h`, sha256); `mg_evidence_lib` (tools/evidence/CMakeLists.txt; `canonjson.h`, `cli.h`,
`commands.h`, the `EvidenceError` exit table used by token_bound.cpp)
**Storage**: none new; reads files only. New file schemas (inputs and report): `mg.spend_tariff/1`,
`mg.spend_accounting_policy/1`, `mg.spend_provider_total/1`, `mg.spend_lane_manifest/1`, `mg.spend_reconcile/1`; the
usage file keeps the MG-1153 14 columns and `mg.budget_journal/1` is unchanged
**Testing**: new program `mg_evidence_spend_reconcile_test` (tests/evidence/spend_reconcile/test_spend_reconcile.cpp,
links `mg_evidence_lib`), registered in tests/evidence/CMakeLists.txt (the evidence area has its own CMakeLists) as
`backlog.cap_0050.ac01_cache_batch_billing_vs_tariff`, `backlog.cap_0050.ac02_reconcile_billed_booked_held`,
`backlog.cap_0050.ac03_unanswered_apart_replay_neutral`, `backlog.cap_0050.ac04_per_lane_sets_subtotals`; plus one CLI
round trip `evidence.spend_reconcile_cli` (tests/evidence/spend_reconcile/cli.cmake: exit codes, refusals, byte-identical
rerun). Existing `evidence.r8_token_bound` and `evidence.r8_token_bound_refusals` and the journal test `core.budget_journal_faults` (tests/ai/budget/budget_journal_check.cpp, which must keep passing after the `replayText()` split) unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI tools and MCP; this feature is operator tooling
**Performance Goals**: linear in journal lines plus usage rows; a 10 000-request run reconciles in under 5 s
**Constraints**: Qt-free, network-free (mg_evidence's configure-time `mg_assert_qt_free` guard stays green); read-only
except `--out`; refuses sealed paths (`holdout`, `bin-root`, `freeze`, `reserve-build`) before opening any file, like
token-bound; no prompt, answer, key, e-mail or path in the report; zero outbound connections in tests (planted files only)
**Scale/Scope**: about 60 lines in budget_journal.cpp/.h, about 450 lines in spend_reconcile.cpp, one test program of
about 400 lines, fixtures under tests/evidence/spend_reconcile/fixtures/

## Constitution Check

- I Native toolchains: standard C++ and CMake only; no new dependency. PASS
- II Offline deterministic core: the reader is pure over bytes; the report is canonical JSON (FR-010). PASS
- III Safe optional integrations: nothing is sent, reserved, resent or switched; the provider page is read by a person,
  never fetched (FR-001, FR-015). PASS
- V Proportionate, honest verification: four acceptance tests with planted failures and an independent answer key; mocks
  and planted inputs never count as real billing. PASS
- VI No unsupported claims: an unknown bill stays absent, never 0 (FR-006). PASS
- VII Privacy: ids, lanes, counts, amounts and codes only (FR-013). PASS
- Evidence boundary: sealed-path refusal before any read, as token-bound. PASS

Post-design re-check: PASS (no Qt, no network, no change to the journal format, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1336-mg-1336-privacy-provider-spend-ledger-operator-interact/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  analysis.md
├── contracts/spend-reconcile.md
└── checklists/requirements.md, checklists/reconciliation.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget_journal.h     # JournalRequestState, JournalRequestDetail, JournalDetails,
                                            # journalRequestDetails(std::string_view bytes)
src/ai/budget_journal.cpp                   # replay split into a pure replayText() shared by replay(); Entry gains the
                                            # reserve and last-settle utc and last outcome; journalRequestDetails()
include/midigenesis/ai/spend_tariff.h       # SpendTariff, parseSpendTariff() (mg.spend_tariff/1), classMicros(), billedMicros(),
src/ai/keys/spend_tariff.cpp                # uncachedEquivalentMicros(): the one fixed-point pricing, also used by MG-1337
src/CMakeLists.txt (MG_CORE_SOURCES)        # add ai/keys/spend_tariff.cpp
tools/evidence/spend_reconcile.h            # SpendInputs, SpendReport, reconcileSpend() (pure), parse helpers
tools/evidence/spend_reconcile.cpp          # parsing, reconcileSpend(), report JSON, spendReconcileCommand()
tools/evidence/commands.h, commands.cpp     # register spendReconcileCommand() beside tokenBoundCommand()
tools/evidence/CMakeLists.txt               # add spend_reconcile.cpp to mg_evidence_lib
tests/evidence/spend_reconcile/test_spend_reconcile.cpp   # backlog.cap_0050.ac01..ac04, answer key, 4 planted reconcilers
tests/evidence/spend_reconcile/cli.cmake    # evidence.spend_reconcile_cli
tests/evidence/spend_reconcile/fixtures/    # synthetic journal, usage, tariff, policy, provider totals, manifests
tests/evidence/CMakeLists.txt               # program + 4 rows + the CLI row
tests/r6/end_user_paths/honesty-reasons.json   # reviewed entry for the new driver program (PASS_REGULAR_EXPRESSION)
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated: new command and schema literals
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # only if the core filter drops the rows (check at implement)
```

**Structure Decision**: the reader goes into the core journal module (one owner of the journal format); the
reconciliation is operator tooling in mg_evidence beside token-bound, which already reads the same usage columns. No
studio, GUI, MCP or workspace change.

**Shared with**: `include/midigenesis/ai/spend_tariff.h` and `src/ai/keys/spend_tariff.cpp` (the tariff and its
fixed-point pricing) are owned here and read by MG-1337's cost records, which must not add a second tariff parser.
Also: `include/midigenesis/ai/budget_journal.h` and `src/ai/budget_journal.cpp` are shared with MG-1338
(which reads `journalRequestDetails()` for its held-reservation listing and must not plan a second reader) and possibly
MG-1334 (per-stream ledgers; not yet specced when this plan was written). tools/evidence/commands.{h,cpp},
tools/evidence/CMakeLists.txt, tests/evidence/CMakeLists.txt and the interface index are shared append-only registration
files with every mg_evidence id. No sibling (MG-1314, MG-1374, MG-1377) plans `spend-reconcile`, these schemas or the
`backlog.cap_0050.*` names.

## Splits

None needed: one reader, one command, one test program (estimated 3 h). No GUI part.

## Complexity Tracking

None.
