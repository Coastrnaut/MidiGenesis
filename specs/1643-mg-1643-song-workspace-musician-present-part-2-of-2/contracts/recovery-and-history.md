# Contract: recovery listing, reopen branch, section move history, dropped notes

| Call | Result | Never |
|------|--------|-------|
| `recoveryListing` | last verified version; each same-id sibling copy (label, openable, error); missing versions | writes, moves or replaces any folder; reports full paths |
| `reopenBranch` | last viewed branch with "last viewed", else main with the reason | changes a head; touches a proposal |
| history entry | `sectionMoves` and a summary naming each move | changes `VersionDiff` or CLI diff output |
| `applyTransaction` | `droppedOverlaps` lists every new note dropped by a same-pitch overlap | changes the music, diagnostics or revisions |

No network, no provider.
