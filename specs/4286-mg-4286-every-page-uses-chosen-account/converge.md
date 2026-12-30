# Converge: MG-4286 (every page uses the chosen Claude account)
Date: 2026-12-24. Commit: a7e6be049e (feat/group-12-studio-window, group 12). Read and run from the code; nothing new
was built for this id in group 12 (the code was already in the branch).
Outcome: converged in code and tests; open tasks are T013 (red on 3bb541766c, not rerun) and T014 (the neighbours of
quickstart.md, not all run). Log: C:/GIT/MidiGenesis-tmp/group-logs/g12/test-2.log: 12 of 12 backlog.mg_4286.* passed.

| Item | (a) Caller from a product entry point | (b) Registered test (labels) | Result |
|---|---|---|---|
| FR-001, FR-002 | Generate > Compose, the Composer session, the Provider studio's status check and batch use the chosen account (window paths of test_mg4286_every_page_account) | backlog.mg_4286.chosen_account_used, compose_refused, session_refused, status_check_refused, batch_refused (tests/qt/CMakeLists.txt:1988, mg_studio_tests test_mg4286_every_page_account) | met |
| FR-003 | the refusal on the page the person uses | the *_refused slots check the page's text | met |
| FR-004 | an open batch stays open | backlog.mg_4286.batch_results_refused | met |
| FR-005 | Retry in the status bar | backlog.mg_4286.retry_uses_chosen_account, retry_refused | met |
| FR-006 | Replace key -> chosen account | backlog.mg_4286.replaced_key_is_used, removed_stored_key_refused | met |
| FR-007 | AI settings change: src/gui/settings_window.cpp:338-340 (settingsChanged -> ModelManager::reloadProviderSettings) | backlog.mg_4286.replace_keeps_other_settings | met |
| FR-008 | Models panel and Provider studio | backlog.mg_4286.rejected_accounts_refused | met |
| FR-009 | no key or full path in messages | invented keys checked absent in the slots | met |
| FR-010 | through the window with invented keys and MOCK stand-ins | all 12 slots | met |

## Acceptance
```
PATH      window: AI settings, choose a key file account; then Generate > Compose (offscreen, MOCK provider stand-in)
INPUT     a key file with two invented accounts; the chosen one removed from the file before the send
SEES      the refusal on the Compose page naming the account (not "Claude refused the key")
STORED    nothing sent; the open batch, if any, unchanged
KILL      not covered by these slots (no paid send happens: the request is refused before it leaves)
NOT       the stored key of Replace key is used only after the person chooses it
TEST      backlog.mg_4286.* (12 slots, tier_gate)
```

Plants (2026-12-24): planted-4286-retry-stored-key caught by backlog.mg_4286.retry_refused and retry_uses_chosen_account.
planted-4286-replace-not-chosen and -replace-old-copy no longer apply (stale); -silent-fallback not run
that day; it ran on 2026-12-23 (joint-23dec-planted-switched.txt).

2026-12-30: T011 and T014 are closed (gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log, test-product.log). T013 stays open: no log of a run on
3bb541766c is kept. What exists instead: joint-23dec-planted-rounds.txt, joint-23dec-planted-switched.txt and planted-4286-retry-stored-key.ctest.log. In them
each test that T013 names is red with at least one planted fault, but rejected_accounts_refused, the control that came with the fix.

2026-12-30, later: T013 is closed with a new text, from an independent read (closeout/reads-g22-c.md). The planted runs of
2026-12-23 take out the part of the fix that decides whose key is used, not the whole fix. No red run exists for: Retry asking
again at every press, FR-007 (another change in AI settings keeps the chosen account), the texts of FR-003 and FR-008, and the
classic window reading the settings again (T011). The tests check the first three on the fix.

2026-12-30, after a second check of the ticks: T011 is open again. Its code is there (src/gui/settings_window.cpp:347), but no
test found in the gate's log goes through the classic window, so the log does not show it. T014 stays closed. The test backlog.mg_4286.classic_window_reads_again was written the same day and is not built yet.
