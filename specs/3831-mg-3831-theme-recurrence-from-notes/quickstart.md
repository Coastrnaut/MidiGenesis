# Quickstart

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_316\.ac0[2-6]$"`: five tests, one per acceptance point.
2. `midigenesis_ws studio melody recurrence --project SONG --json`: themes, declared hook, outcome.
3. `midigenesis_ws studio edit hook --project SONG --track 2 --start-bar 0 --end-bar 2 --base-revision REV --json`, then step 2 again: `declared_hook.source` is `marked`.
4. `midigenesis_ws studio edit hook --project SONG --clear --base-revision REV2 --json`: step 2 gives the first report again.

## Planted failures

Each test was run once with the old behaviour put back in `src/analysis/hook_recurrence.cpp` (a separate copy of the file was compiled; the repository file was not changed). All five failed:

| Test | Old behaviour put back | First failed check |
|------|------------------------|--------------------|
| `backlog.r8_316.ac02` | a place counts only when its notes carry the theme's tag | three returns, one in each section with the theme |
| `backlog.r8_316.ac03` | the mark is not read | the declared hook comes from the mark |
| `backlog.r8_316.ac04` | a place with another first pitch is dropped | the moved returns are places |
| `backlog.r8_316.ac05` | the places of the other themes are added to the hook | two places of the hook |
| `backlog.r8_316.ac06` | without a recorded theme the search stops | a repeated figure is reported |
