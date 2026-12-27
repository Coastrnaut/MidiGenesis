# Data model: MG-4141

Edit result (JSON, writer): existing fields unchanged; for a no-op `source` = parent text, `source_sha256` = its hash,
`unchanged` = true, `receipt.source_sha256` / `receipt.midi_sha256` = parent text and its MIDI, `edit_trace.after_sha256`
= parent hash, no `register_overlaps`. For an edit that changes notes: `register_overlaps` = [{lane, with, bars[]}]
when non-empty (bars 1-based by onset; pitched lanes only).
