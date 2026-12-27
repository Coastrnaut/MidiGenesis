# Contract: `studio album reprise` and the `reprise_marks` member of `studio album duplicates`

## studio album reprise --project P [--json]
- List mode (no `--mark`/`--unmark`): read-only; `{"marks": [...], "album": "<token>"}`; exit 0.
- `--mark --from T:PART:A-B --to T:PART:A-B [--note TEXT] --base TOKEN`: new album revision with the mark appended;
  exit 0 with the new token. Refusals: stale base `ws.album.stale` (exit 7), assistant `ws.album.not_permitted`,
  bad passage `studio.usage.argument` (exit 2), invalid mark `ws.album.reprise.field`, duplicate
  `ws.album.reprise.duplicate`, 17th mark `ws.album.reprise.count` (exit 5).
- `--unmark N --base TOKEN`: new revision without mark N; unknown N `studio.usage.argument`.

## studio album duplicates (unchanged when the album has no marks)
- With marks: `reprise_marks` list (see data-model.md); a pair's `flags` no longer hold the flags an honoured mark
  covers; `verdict` from the remaining flags.
