# Quickstart: MG-3337

1. Build Release with the agent preset.
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.mg3337\.|cli\.export_preview$|cli\.score_check$|cli\.r7_smf$)"`.

The fixtures are built by the tests in their own work folders, one per source ask (see the spec's AC table), plus the draft's
three rows.
