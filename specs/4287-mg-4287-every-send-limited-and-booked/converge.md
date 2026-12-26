# Converge: MG-4287 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Product code c99fa763dd and tests 28b475cefe, fc87048887, 54a02abeb1 (all in integ/rolling
  4041d3eb79, the base of feat/group-19-studio-window); this group: clarify 35db452af1 (research R161; lead ruling B: a
  run sends the calls that fit and then stops, MG-833 stays, no refuse-before-send gate) and the part journey eac71c0bec.
  Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t5.log (green); plants and red logs in C:/GIT/MidiGenesis-tmp/spec-handover/
  (planted-4287-*, red-g19-roundA/B.log).
- Outcome: DONE. Visible text (not privacy or consent wording): the cost view's sentence "Batch requests sent from the
  Provider studio are not included here; ..." (src/gui/cost_token_panel.cpp:74). No golden change.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, SC-001 limits over all Composer runs | src/gui/mainwindow.cpp:652 (session ledger kept across runs) | backlog.mg_4287.session_limit_over_runs, .session_cancelled_run_counts, .session_count_goes_on_in_song, .no_limit_runs_both |
| FR-002, SC-002 status check entered first | src/gui/provider_studio.cpp:1336 > mainwindow.cpp:682 enterInSongRecord | backlog.mg_4287.status_check_entered, .no_song_no_entry |
| FR-003, SC-004 connection test limited | src/gui/panels.cpp:1030 (studioChainLimits) > mainwindow.cpp:558 | backlog.mg_4287.connection_test_limited, .connection_test_entered |
| FR-004, SC-003 unwritable record: nothing sent | enterInSongRecord refusal | backlog.mg_4287.status_check_unwritable, .connection_test_unwritable |
| FR-005 a stopped test names the reason | provider_studio.cpp:1377 (budget.persistent) | backlog.mg_4287.connection_test_limited |
| FR-006, SC-005 cost view names batches | src/gui/cost_token_panel.cpp:74 | backlog.mg_4287.cost_view_names_batches |
| FR-007 no automatic resend | — | test_group19_studio_journey (0 resend after kill) |
| FR-008 Claude Code routes unchanged | — | existing tests pass (SC-006) |
| FR-009 the person's way, mocks only | the window's buttons | test_mg4287_every_send_booked (all slots, tier_gate) |

Planted faults (each red, green after revert): planted-4287-session-counts-anew, planted-4287-check-not-entered,
planted-4287-test-unlimited, planted-4287-batch-sentence-dropped.

Acceptance (research template):

```
PATH      window: Provider studio > Check status with a song open (offscreen; a loopback mock provider)
INPUT     an invented key; a song folder; a request limit of 1
SEES      the status check's result line; with the limit reached, the connection test says nothing was sent and names the
          limit's reason
STORED    one cost-record entry for the check, written before the request reaches the mock
KILL      test_group19_studio_journey runs the check in a child studio, kills it after the entry (fails if not killed),
          restarts on the same song: the entry is there once, the mock saw 1 request, nothing is sent again
NOT       an unwritable record: 0 requests; a second connection test over the limit: 0 requests
TEST      test_group19_studio_journey (gate tier); backlog.mg_4287.* (11 slots)
```
