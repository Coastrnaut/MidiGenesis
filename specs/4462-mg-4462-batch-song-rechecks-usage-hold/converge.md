# Converge (first look, the builder's own): MG-4462

Date 2026-12-24. Commit: feat/t1-parts-c 7ebb54254c (built and run in slot-4; the fake Claude Code program only). Outcome: FR-001..FR-008 and
SC-001, SC-002 have code and passing tests on the command line; the studio passes the same hold to its route (src/gui/studio_shell.cpp:1164),
but its Run page test `gui.factory_run_page_hold` (T009, SC-003's second path) is left out: the MG-4572 runner has not landed. Planted faults:
C:/GIT/MidiGenesis-tmp/spec-handover/planted-4462-*.patch, red logs in spec-handover/4462-plants-run-2026-12-24/.

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR-001 | src/qt/factory_cli_route.cpp:57 (`beforeStart`, after the program check and the Offline look) | `cli.factory_hold_before_start` (a note written during cell 2's check of the program) | passes; red with planted-4462-before-check, planted-4462-today |
| FR-002 | src/ai/factory/factory_run.cpp:264 (`usageHoldCode`), :306 (classify), :1690 (halt: extra usage stopped, other codes paused) | `cli.factory_hold_before_start` (exit 5 extra usage; exit 4 unreadable, at both looks) | passes; red with planted-4462-looks-differ, planted-4462-unknown-no-hold |
| FR-003 | factory_run.cpp:1181-1194 (the runner's look with `--auto-usage` and typed figures) | `cli.factory_hold_before_start` (typed figures case) | passes; red with planted-4462-auto-usage-only |
| FR-004 | src/cli_ws/factory_host.cpp:88 (the studio route's own reader `CliStudioRoute::storedUsageHold`), studio_shell.cpp:1164 | `cli.factory_hold_before_start`; `test_factory_panel` (Run page, typed figures) | command line passes; red with planted-4462-no-cli-hold; studio page test T009 left out |
| FR-005 | the refused song is never sent again by itself | `cli.factory_hold_before_start` (run again: only cell 1 ever started) | passes |
| FR-006 | no hold: unchanged | `cli.factory_hold_before_start` (NOT: 3 sends), `core.factory_run`, `test_factory_ask` | passes |
| FR-007 | factory_run.cpp:1191 (the gate lets the song through as held), :1310 (refused attempt, nothing started), :1642 (no after-send reading) | `cli.factory_hold_before_start` (attempt refused with the code, no stream.jsonl, 0 --version starts; canaries never in any output or run file) | passes; red with planted-4462-no-earlier-check |
| FR-008 | docs/cli/README.md:1032-1036 | `docs.factory_hold_before_start_text` | passes |
| SC-001 / SC-002 | as FR-001 | `cli.factory_hold_before_start` | pass |
| SC-003 | command line and studio give the same code | `cli.factory_hold_before_start`; `gui.factory_run_page_hold` left out | 1 of 2 paths |

User path (B13.6), as built:
```
PATH      midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --jobs 1 --auto-usage --fake-claude FAKE
INPUT     3 cells; after cell 1 the test writes an extra-usage note beside the login's usage state (MG_TEST_USAGE_SHARE_DIR)
SEES      exit 5; "cell 2: ... held until <time> ... nothing was started"
STORED    cells/002/attempt-1/record.json state refused, code cli.usage.extra_usage, no stream.jsonl; no --version start for cell 2
KILL      the same command again: exit 5, still only cell 1 started
NOT       no note: 3 sends
TEST      cli.factory_hold_before_start
```
Readings noted: the last look is proven with a wrapper program (a .cmd or sh file that starts the fake), because the factory asks such a
program for its version before every song (MG-4116); the fake writes the note at that --version answer (FAKE_CLAUDE_VERSION_MARK, test tool
only). The shared hold function of plan T002 is the studio route's own `storedUsageHold` called on a route object made for the login, not a
new free function: one reader, no copy. Behaviour change named for the owner: a song held at the runner's look now gets a refused attempt
(FR-007); the MG-3929 amendment 001 test (`test_factory_panel`) was updated to it. The studio's Ask view route (src/gui/factory_ask_view.cpp)
gets no hold of its own here (not named by the spec).

After the product run: `cli.factory_auto_usage` (MG-3929 FR-014) checked that the song after an extra-usage reply has no attempt folder;
with MG-4462 that song is held at the gate and keeps a refused attempt with no stream. The check now accepts a refused, unsent attempt
(99d2b4d34a), as `test_factory_panel` does.

Ask view (lead decision under decision 449): it sends through Claude Code (FactoryAskView::cliEnv builds the checked factory CLI
route), so it gets the same stored-hold look before each start (src/gui/factory_ask_view.cpp, facts.usageHold). Test:
`test_factory_ask` storedHoldRefusesBeforeTheStart (a note written right after the reading refuses song 1; no stream; stop code
cli.usage.extra_usage). Plant: planted-4462-ask-no-hold.patch.
