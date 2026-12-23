# Contract: merge reply and cleanup reason (MG-4263)

Merge reply (`studio branch merge --json`, ws CLI merge, MCP merge tools; the window shows the same items):

- `left_out`: as MG-4159, plus every note change outside a track or bar scope, by part `note:<id>` with the reason
  `outside_scope`; grouped summary `rest`: [{"track": <id>, "bars": "A-B", "changes": N}]. Never empty while a rest exists.
- `partial`: true when the merge leaves a rest and is recorded with one parent (the draft stays mergeable). A rest is what the scope left
  out, and, in every merge, what only a lock of the target kept out (`left_out` with the reason `locked`).
- `decided_earlier`: [{"item": key, "version": <draft version>}] kept for the target without a question: an earlier limited
  merge settled it with another value than the draft's, and the draft did not change it since.
- `earlier_partial`: [{"item": key, "reason": "left_out_by_earlier_merge", "merge": <version of that merge>}] taken on
  apply, named in the preview first.
- `unclear`: [{"item": key, "reason": "neither_side" | "unreadable", "merge": <version>}]; an item is also a conflict row, a
  whole merge that cannot be worked out is named `version:<merge>` and stands in `left_out` with the reason `unclear`.
- Refusal for a missing scope: error `ws.merge.scope` (exit 2, its existing usage mapping in src/cli/studio/studio_core.cpp:237): "track 99 is in neither song; nothing was written" /
  "bars 90-95 are past the end of both songs; nothing was written".

  The entry with `track` 0 and empty `bars` counts what is no note: tracks, chords, sections, settings, tempo, key.

The window shows these lists by track and bars ("track 2 (Bass) bar 5"); keys such as `note:57` are in the JSON reply only.

A merge refused with `ws.merge.nothing` has nothing left to bring: everything of that draft version is taken or settled.

Merge window only: an `earlier_partial` item is a row of its own (conflict reason `left_behind_earlier`) with the preset
answer Take incoming; Keep current is remembered as decided. A whole track has no row: it is taken, and the window says so. The command line and the MCP tools take these items.

Cleanup (`studio storage cleanup` and the studio's cleanup list): reason `rest_not_merged` on a draft that was taken only
in part and holds changes the taking branch does not have, `rest_unknown` when that cannot be told; such a draft is never
eligible.

`studio storage cleanup [--drafts REV|NAME,... [--confirm CODE [--lose-unmerged]]]`:

- result `drafts`: [{revision, branch, role, rejected, removable, reasons, left_over?}]; `left_over`: {not_in, items,
  parts: [{track, bars, changes}], text, unknown?}; `removed`: boolean.
- with `--drafts`, also `plan`: {revisions, branches, content_items, freed_bytes, losses: [{revision, branch,
  left_over}], code} and `needs_lose_unmerged`. Nothing is removed without `--confirm`.
- `--confirm CODE` removes exactly the previewed drafts. With losses and without `--lose-unmerged`: refused
  `ws.cleanup.left_over` (exit 7), the message names the changes, nothing removed. A changed workspace:
  `ws.cleanup.changed` (exit 7). An unknown draft, or `--confirm` without `--drafts`: `studio.usage.cleanup` (exit 2).
- Only assistants' drafts are listed; a person's branch is never offered.
