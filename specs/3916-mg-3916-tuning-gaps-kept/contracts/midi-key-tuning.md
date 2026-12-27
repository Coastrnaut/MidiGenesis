# Contract: MG-3916

- MIDI file of a tuned song with tuning gaps: per key-tuned note, on its channel's part track,
  `F0 7F 7F 08 02 00 01 <key> <xx> <yy> <zz> F7` at the note's start (before its note-on) and
  `F0 7F 7F 08 02 00 01 <key> <key> 00 00 F7` at its end (after its note-off). At tick 0 on each such channel:
  CC101=0, CC100=3, CC6=0, CC101=127, CC100=127.
- Export report items as in data-model.md. dropAudibility("tuning_gap") is `audible` (default branch, unchanged).
- Songs without a tuning record, and tuned songs without gaps: byte-identical.
- Test `backlog.cap_0501.ac01_fix_remaining_midi_export_drop`, output `tuning_gap_kept_check: OK`.
