# Contract: `studio album duplicates --controls` (MG-2704)

Command: `midigenesis_ws studio album duplicates --project <dir> [--album <token>] [--controls] --json`

- Without `--controls`: unchanged MG-746 output (`outcome`, `album`, `order`, `tracks`, `report`, `note`), byte-identical.
- With `--controls`: the same fields plus `controls` (see data-model.md), schema `mg.album.duplicates.controls/1`.
  `outcome` stays the MG-746 verdict; the controls never change it.
- Params schema gains `"controls": {"type": "boolean"}`; side effect stays `read`; exit codes unchanged.
- Statement: "Controls are advice about this guard on this album: planted copies, a baseline, palettes and the motif
  mask. They change no song and no order and are not a judgement of originality or merit."
- Core API (Qt-free): `Result<DupControlsReport> albumDuplicateControls(songs, bibleMotifs, const AlbumDupReport& base)`,
  `Json albumDuplicateControlsJson(const DupControlsReport&)`, and the probe transform
  `Composition dupProbe(const Composition&, DupProbeKind)` (exposed for the planted-fault tests).
