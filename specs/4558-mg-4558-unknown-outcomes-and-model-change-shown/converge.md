# MG-4558 converge record (first look by the builder, 2026-12-24)

Commit: feat/t1-parts-m, code at 041dc6fa9d (tests: test-5.log; product run at 0bf579c036: product-1.log, 4658 of 4659 passed, the failure governance.interface_index is "studio keys import", not in this change). Build: slot-6, windows-msvc-ninja Release, target
mg_studio_tests. Outcome: PART (US1 and the composer half of US2 built and tested; the workbench line and three test cases are
open, below). The converge that counts is the outside one the lead names, on the commit after the final merge of main.

## FR/SC table

US1 entry point: studio window (Studio 2.0 shell, src/gui/studio_shell.cpp:332 installs the status) > open a song folder
(StudioDocument::attachWorkspace, signal workspaceAttached) > src/gui/ai_connection_wiring.cpp:79-84 > :87-101
refreshUncertainCount > src/gui/connection_status_indicator.cpp:38 setUncertainCount, :44 refreshText.
US2 entry point: Composer session dock > "Start from MGL plan" (src/gui/composer_session.cpp:1773, :1814) > start() :589 >
:685 roleModelChanges() (:695-731) > :686-690 the session record saved > runAsync :736, status lines :741-742, first request
:750.

| Id | Code (file:line) | Test (ctest name, labels) | Planted fault, red log |
|----|------|------|------|
| FR-001 | connection_status_indicator.cpp:44-57 (full text, tooltip, accessible description with the count; compact text the state) | backlog.mg_4558.ac01 (tier_gate) | planted-4558-one-argument-text, planted-4558-count-in-compact |
| FR-002 | ai_connection_wiring.cpp:79-84 (folder open, song change, each status change) | backlog.mg_4558.ac01: open, reopen, other folder | planted-4558-not-read-at-open; see open item 1 |
| FR-003 | composer_session.cpp:695-731 (session drafts "session/...", provider roles in role order, announceRoleModelChanges) | backlog.mg_4558.ac02 (tier_gate): two changed roles, two lines in order; same model and no draft: none | planted-4558-no-line |
| FR-004 | composer_session.cpp:686-690 (record saved before runAsync), :741-742 (status) | backlog.mg_4558.ac02: status and record hold the lines when request 1 reaches the provider | planted-4558-recorded-after-request |
| FR-005 | nothing resent; no question added | ac01: attempts stay 2, verify sends 0; ac02: one consent question only, provider calls = requests | - |
| FR-006 | 0 and no change: texts as today | ac01 first window and other folder: "AI: offline"; existing indicator and composer tests | - |
| FR-007 | wiring sums every stored budget period (cost_token_view budgetPeriods); lines are announceRoleModelChanges text | ac01 (two periods counted); ac02 (lines equal the program's own) | planted-4558-one-period-only, planted-4558-own-words |
| FR-008 | docs/guides/ai-composer.md opening paragraph | docs.mg_4558_ai_guide_text (labels docs; MG_GATE_DOCS) | planted-4558-page-unchanged |
| SC-001 | as FR-001 | backlog.mg_4558.ac01 (2 of 2 openings) | as FR-001 |
| SC-002 | as FR-004 | backlog.mg_4558.ac02 | as FR-004 |

Red logs: C:/GIT/MidiGenesis-tmp/spec-handover/4558-plants-run-2026-12-24/ (summary.txt).

## User paths (P7 template)

```
PATH      window: studio (offscreen) > open a song folder whose two studio periods each hold a dispatched attempt without result
INPUT     the folder written by a first window that stopped after markDispatched
SEES      status text, tooltip, accessible description "AI: offline; 2 requests with no known outcome, not resent"; compact "AI: offline"
STORED    both attempts uncertain; no new attempt
KILL      close and reopen: the same text, still 2 attempts
NOT       a folder without such attempts: "AI: offline"
TEST      backlog.mg_4558.ac01 (tier_gate)
```
```
PATH      window: studio (offscreen) > Composer session > Start from MGL plan, mock remote, model mock-model-2
INPUT     stored session drafts of the first provider roles made by mock (mock-model) and offline (native), the third by mock-model-2
SEES      the Start status holds one line per changed role, in role order
STORED    the session record (composer.session draft) holds model_changes before request 1
KILL      before Start: nothing recorded, 0 requests; holding request 1 and closing the window is not tested (open item 2)
NOT       the third role (same model) and roles without a draft: no line; the offline route: no line, nothing sent
TEST      backlog.mg_4558.ac02 (tier_gate)
```

## Since the open items below were written (builder's note, 2026-12-31; not built or run yet, no box ticked)

- Item 1 (T002, T010): `uncertainCountShown` now keeps a stored receipt for one of the two attempts. The settle action goes
  from 2 to 1, and the next open says 1. The attempt without proof is held as before.
- Item 2 (T005, T011): `modelChangeShownBeforeSend` copies the song folder while request 1 is held and opens the copy: the lines are
  in the session record, request 1 has no known outcome, and nothing is sent again. The mock-to-real switch stays out (Edge Cases).
- Item 3 (T012): the lead's ruling of 2026-12-24 (Clarifications, T007) already drops the workbench case. The lead only has to
  confirm that it answers T012.

## Open items (boxes stay open)

1. US1 scenario 3 / FR-002 "after each settle": the studio window has no settle action. The test runs the product's settle
   (ProviderBudgetLedger::verifyUncertain, as `studio provider verify`) on a fixture without request-journal proof: both attempts
   are held and the count read again stays 2. A settle that lowers the count needs a fixture with journal proof (not built).
2. T005: not tested: the mock-to-real switch with the same names (cannot happen here: the profile is the provider kind name);
   closing while request 1 is held, then reopening (request 1 uncertain, not resent).
3. T007 / backlog.mg_4558.ac03 (workbench run): left out. The composer workbench (src/gui/composer_workbench.h:1-6) consults no
   provider and sends nothing, so it has no send to announce; the spec's workbench case needs a decision (drop it, or name the
   run it means).
