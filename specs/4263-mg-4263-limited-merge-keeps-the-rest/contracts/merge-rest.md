# Contract: merge reply and cleanup reason (MG-4263)

Merge reply (`studio branch merge --json`, ws CLI merge, MCP merge tools; the window shows the same items):

- `left_out`: as MG-4159, plus every note change outside a track or bar scope, by part `note:<id>` with the reason
  `outside_scope`; grouped summary `rest`: [{"track": <id>, "bars": "A-B", "changes": N}]. Never empty while a rest exists.
- `partial`: true when the merge leaves a rest and is recorded with one parent (the draft stays mergeable).
- `decided_earlier`: [{"item": key, "version": <draft version>}] kept for the target without a question.
- `earlier_partial`: [{"item": key, "reason": "left_out_by_earlier_merge", "merge": <version of that merge>}] taken on
  apply, named in the preview first.
- `unclear`: [{"item": key, "reason": "neither_side" | "unreadable", "merge": <version>}]; each is also a conflict row.
- Refusal for a missing scope: error `ws.merge.scope` (exit 2, its existing usage mapping in src/cli/studio/studio_core.cpp:237): "track 99 is not in the song" / "bars 90-95 are past the
  end (the song has 8 bars)"; nothing written.

Cleanup (`studio storage cleanup` preview and the studio's cleanup list): reason `rest_not_merged` on a draft whose
version holds changes not merged anywhere; such a draft is never eligible. A removal on purpose names the left-over
changes and needs its own confirmation.
