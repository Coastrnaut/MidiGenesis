# Contract: exact preview apply

## `gen::applyPreviewExact(Composition& song, const StrategyPreview& preview, StableId target = 0)`

- Runs `applyPipeline` with the preview's pipeline and stored result; `target` (non-zero) replaces the output track.
- Ok only when the target track's added notes equal `preview.notes` one for one (start, duration, pitch, velocity, in
  canonical order) and no note was dropped or shortened; the song is changed only then.
- Errors: `preview.differs` ("N of M previewed notes would be dropped or shortened ..."), and the pipeline's own errors
  (`pipeline.locked_track`, `pipeline.unknown_track`, ...). On error the song is unchanged.

## `ws::PreviewSlot`

- `hold(preview, baseToken, branchId)`: keeps one preview (replacing any earlier one). Writes nothing.
- `dismiss()`: clears it. Writes nothing.
- `apply(DocumentBridge&, StableId target, label)`: `ws.preview.none` when nothing is held; otherwise
  `applyPreviewExact` on the bridge's score, then `DocumentBridge::approve(song, baseToken, label, branchId)`: exactly one
  version, or the bridge's refusal (`ws.service.stale`, `ws.bridge.branch`, ...) with nothing stored. On success the slot is
  empty.

## Test

`backlog.cap_0223.ac01_apply_equals_preview` prints `preview_apply_check: OK`.
