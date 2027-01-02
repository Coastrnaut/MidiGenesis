# Contract: `studio analyze --all --trace FILE`

- FILE: an `mg.export.occurrences/1` sidecar of the same SMF (`midi_sha256` equal), else exit 2 `studio.usage.trace`.
- Without `--all`: exit 2 `studio.usage.trace` ("--trace needs --all").
- Output: `result.lead_repetition.leads[i]` gains `traced: true`, `marked_bar_copies`, `distinct_bars` (different bars, marked copies included), `unmarked_copies` (bars written out again) and, when flagged, `loop_filled: {distinct_bars, unmarked_copies, sounding_bars}`; `findings` gains `melody.loop_filled`. Every other field equals the output without `--trace` except the looping findings that marked copies remove.
- Without `--trace`: byte-identical to today.
