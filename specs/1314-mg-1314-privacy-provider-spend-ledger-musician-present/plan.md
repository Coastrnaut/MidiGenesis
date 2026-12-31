# Implementation Plan: Billed spend shown apart from booked reservations (MG-1314)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-485 ledger already decides how each attempt is charged: `attemptCharge` (src/workspace/provider_budget.cpp:84)
charges an attempt at its reservation when it is reserved, dispatched, uncertain or cancelled after sending, or when its
usage is unknown, and at its reported-usage cost otherwise; `sumUsage` (provider_budget.cpp:114) adds every charge into
one `knownCostMicros`. Every musician display reads that one figure: `totalsText` (src/workspace/cost_token_view.cpp:135,
the MG-463 cost tab and the AI activity line), `sessionJson` of `budget show` (src/cli/studio/studio_provider.cpp:657,
`usage.known_cost_usd`) and `ActivityCost` (include/midigenesis/orchestration/ai_activity.h:52, filled in
src/orchestration/ai_activity.cpp:296). This feature adds one classification next to `attemptCharge`, `chargeBasis()`
(released, billed or booked, by the same rule), and one per-session split, `spendSplit()`, and shows the two amounts in
the three displays beside the unchanged combined figure. Nothing is stored, so older workspaces show the split at once.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core workspace ledger (`include/midigenesis/workspace/provider_budget.h`,
`src/workspace/provider_budget.cpp`), cost and token view (`include/midigenesis/workspace/cost_token_view.h`,
`src/workspace/cost_token_view.cpp`), AI activity (`include/midigenesis/orchestration/ai_activity.h`,
`src/orchestration/ai_activity.cpp`), studio CLI (`src/cli/studio/studio_provider.cpp`, row `budget show`)
**Storage**: none new (derived from stored `provider_attempts` rows; no migration)
**Testing**: new Qt-free program `spend_split_check` (tests/core_standalone/spend_split_check.cpp, links mg_core and
mg_studio_cli) registered in tests/privacy_provider.cmake as `backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser`;
existing `core.cost_token_view` (tests/composer_controls.cmake), the `r6_studio_provider_check` tests
(tests/cli/studio/provider/provider.cmake) and the ai_activity core tests stay unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: one extra pass over a session's attempts per display (already read for `sumUsage`)
**Constraints**: mg_core stays Qt-free and network-free; read-only displays (no reserve, send, retry, resend, provider or
key switch); no prompt, response, credential, e-mail or path in any field; zero outbound connections in tests
(MemoryWorkspaceStore with planted attempts, mock profile ids only)
**Scale/Scope**: about 60 lines in the ledger and view, 10 in the CLI row, 10 in AI activity, one test program

## Constitution Check

- I/II Qt-free, offline core: the classification and split live in mg_core (src/workspace); no Qt, no network. PASS
- III Safe optional integrations: displays are read-only; reservation before send, no resend and no silent provider or
  key switch are untouched (no admission code changes). PASS
- V Proportionate verification: one focused test program plus the existing cost-view, CLI and activity tests. PASS
- VI Honest quality: billed is labelled "from reported usage", and the existing "the provider's bill is not known here"
  note stays; unknown costs stay lower bounds per group. PASS
- VII Privacy: new fields are integers and counts only. PASS
- Studio 2.0: no competing score or ledger; one charge rule (`attemptCharge`) feeds both the split and admission. PASS

Post-design re-check: PASS (no new dependency, no migration, no golden rewritten; existing JSON fields unchanged).

## Project Structure

### Documentation (this feature)

```text
specs/1314-mg-1314-privacy-provider-spend-ledger-musician-present/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/spend-split.md
└── checklists/requirements.md, checklists/spend-display.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/spend_split.h       # ChargeBasis, chargeBasis(), SpendGroup, SpendSplit, spendSplit()
src/workspace/spend_split.cpp                     # chargeBasis() by the rule of attemptCharge(); spendSplit()
include/midigenesis/workspace/cost_token_view.h   # CostTokenView.split
src/workspace/cost_token_view.cpp                 # costTokenView fills split; totalsText states billed, booked, total counted
src/cli/studio/studio_provider.cpp                # sessionJson: usage.billed / usage.booked objects; budget show schema text
include/midigenesis/orchestration/ai_activity.h   # ActivityCost billed/booked fields
src/orchestration/ai_activity.cpp                 # fill them from CostTokenView.split
tests/core_standalone/spend_split_check.cpp       # backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser
tests/privacy_provider.cmake                      # one program and one test row
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # only if the core filter drops the row (check at implement)
```

**Structure Decision**: extend the existing ledger, view, CLI row and activity summary; no new library, command or
tool, so the interface index (names only) is unchanged. The studio cost panel (src/gui/cost_token_panel.cpp) shows the
core `totalsText`, so it gets the new wording without a GUI change.

**Shared with**: tests/privacy_provider.cmake is shared with every spend-ledger sibling (MG-1334..1338, MG-1374..1378:
each adds its own rows). include/midigenesis/workspace/provider_budget.h and src/workspace/provider_budget.cpp are the
MG-485 ledger also extended by MG-2529 (specs/2529-..., `eligibility`, `uncertaintyView`, guard fields); this plan adds
only `chargeBasis`/`spendSplit` and touches no admission code. src/cli/studio/studio_provider.cpp is also edited by
MG-2529 (`budget check --calls`, `budget uncertainty`) and MG-1375 (new row `budget overruns`); this plan changes only
`sessionJson`. MG-1374 also edits provider_budget.cpp (`admit`, `reservationFor`), not `attemptCharge`/`sumUsage`.
MG-1336 reconciles billed, booked and held amounts of mg_evidence lane journals (tools/evidence/spend_reconcile.cpp),
a different artifact from the studio ledger split here; the words billed and booked mean the same in both. Read the committed sibling
folders 1374 and 1377 (key-ring files only): no function, field or test name here is planned there.

## Results

Runs of 2026-12-31 on Windows (Release) at fbe4158086; the logs lie outside the repository, in closeout/logs-group-1. Stand-ins and planted
sessions only: no provider was contacted.

| Test | Result | Log |
|---|---|---|
| backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser (`spend_split_check`) | passed | t53.log:553 |
| core.cost_token_view | passed | t53.log:595 |
| cli.r6_studio_provider | passed | t53.log:283 |
| core.r6_studio_provider_select | passed | t53.log:673 |
| core.r6_studio_consent_flag | passed | t53.log:685 |
| core.r6_studio_no_fallback | passed | t56.log:59 |
| core.ai_activity | passed | t56.log:61 |
| governance.interface_index | passed | t54-lists.log:16 |

governance.r6_test_honesty is not in these logs as passed: it was red for tests of other features (t41.log), and the gate answers for it.
SC-003 is met inside `spend_split_check`, which compares a view with one combined figure; no fault was planted in the program. The words
on the screen wait for the owner's yes.

## Splits

- GUI split (studio window slot, new id needed): show billed and booked as separate columns or labels in the cost tab
  (src/gui/cost_token_panel.cpp) and in the activity panel, beyond the core text this feature delivers.

## Complexity Tracking

None.
