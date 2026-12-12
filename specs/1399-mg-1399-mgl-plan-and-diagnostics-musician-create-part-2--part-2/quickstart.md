# Quickstart: title from the brief (MG-1399)

1. `midigenesis_ws create song --title Workspace`
2. `midigenesis_ws compose song --brief "a slow waltz titled \"Glass Harbour\"" --rounds 0 --json` reports the title
   `Glass Harbour`.

Test: `ctest -R cli.compose.title_from_brief` (run deferred to the final test run).
