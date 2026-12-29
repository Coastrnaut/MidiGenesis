# Amendment 001: rulings 327 and 356 taken over onto newer code (MG-4573)

Status: draft, 2026-12-29. The spec, plan and tasks of 2026-12-25 and their code (820418b014, e4c4c3838b) had never been joined, so main still
stopped a batch with `factory.usage_headroom_weekly` below 100% of the week. Taken over by meaning; not built or run yet.

## What is new against the branch of 2026-12-25

1. **A login whose report has only the weekly figure (reversible decision).** FR-001 says that a reading without a five-hour figure lets no song
   start, and that the batch pauses when no full report has one. MG-3770 FR-003 (recorded as passed) says that such a reading is valid and that
   the five-hour pause does not apply. Both hold when the pause needs an estimate: the runner always asks for its own full report first; it
   pauses only when there is an estimate that has nothing to be checked against. With no estimate FR-002 applies: "the figure check of today".
   Otherwise such a login could never start a batch.
2. **A song that is booked already (MG-5245).** Its usage is read once more after a wait for the runner's lock. It can't wait for another song
   any more, so when it no longer fits beside the songs still going, that is the refusal of FR-003 (paused, or waiting with `--wait-for-reset`).
3. **The studio's two factory pages** (Ask view, Run page) get the full reading as well. On the old branch only the command line had it.
4. Stop and Pause end the wait for an own song at once, asked in the window, with Ctrl+C (MG-4848, MG-4852) or as a STOP or PAUSE file in the
   run folder. The wait for a quiet computer sees the files at once as well.
5. The reader gets the time as an argument instead of a member of the shared route, because the send window and a batch can ask one route at once.
6. **A reply's event never hides the five-hour figure of a report** (found by the first run, 2026-12-29). A report takes a while. When another
   song's reply came meanwhile, its event (weekly figure only) was newer, and the route returned the event instead of the report: the figure
   was "unknown" after a full reading, no estimate was made and the next song was sent. Now the report's five-hour figure stays, with the
   larger weekly figure (`ownReportBeside`). A newer full reading, a refusal and extra usage bind as before.

## Limits

- Songs that start together have no reading after a song yet. With the default of 8 songs at once and no planned use of one song, up to 8 songs
  start at any figure below the pause limit (FR-002: without an estimate, today's figure check).

- A Stop doesn't cut short a usage report that Claude Code is making: `readUsageFull` takes no stop flag, as the batch's plain reading takes
  none. Ctrl+C on the command line does, twice. The Stop holds as soon as the report has come; nothing is sent before.
- The estimate is the largest share of one song, and other programs on the same login may be in it. When it alone reaches the pause limit,
  the folder pauses for good (ruling 327). **Question for research:** is one song enough evidence for that?

## Tasks

- [ ] A001 Items 1 to 5 in src/ai/factory/factory_run.cpp, src/gui/factory_ask_view.cpp, src/gui/factory_run_page.cpp, src/gui/studio_shell.cpp and
  src/qt/cli_studio_route.cpp
- [ ] A002 Tests: `core.factory_usage_estimate` (a booked song that no longer fits); `core.factory_run` and `test_factory_ask`
  weeklyOnlyReadingNotReported stay as they are (item 1)
- [ ] A003 Tests of the studio pages' full reading (item 3): `test_factory_ask` fullReadingAnswersTheCheck, `test_mg4852_stop_is_certain`
  rerunReadsTheUsage
- [ ] A005 Item 6: `ai.cli_usage_reader` ownReportCases, `test_claude_cli_usage_reader` aReplysEventNeverHidesTheReportsFiveHourFigure,
  `cli.factory_usage_headroom` and `cli.factory_auto_usage` (red at 9376145e3d)
- [ ] A004 The waits see the STOP and PAUSE files (item 4): `core.factory_reset_wait`, ownWaitSeesTheFiles
