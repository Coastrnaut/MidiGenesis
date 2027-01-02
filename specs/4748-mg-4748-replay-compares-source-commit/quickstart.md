# Quickstart: check the feature

Needs a Release build with the targets mg_core_tests, mg_qt_tests and midigenesis_ws.

1. `ctest -R "^backlog\.mg_4748\."`: the planted commits, the first difference and the older song.
2. `ctest -R "^(backlog\.r8_362\.|mcp\.r6_plan_replay|cli\.r6_studio_reproduce)"`: the reports of before.
3. By hand: `midigenesis_ws studio reproduce --project SONG --json` on a song of the same clean build says "this build wrote the
   record"; on a song of an earlier build it names both commits.

Expected entries: [contracts/replay-report.md](contracts/replay-report.md).
