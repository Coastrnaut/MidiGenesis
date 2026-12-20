# Contract: MG-2071 drum idioms

- Trap (`preset.id == "trap"`): for every section i with a following section, and every Drums track with at least one
  closed or pedal hi-hat onset in section i: the closed/pedal hi-hat onsets in [end - beat, end) are removed and 8 closed
  hats are added at end - beat + k * beat/8 (k = 0..7). The last section is never changed.
- Lo-fi (`preset.id == "lofi_hiphop"`): in 4-beat simple-metre bars, every snare (GM 38 or 40) of a Drums track whose onset is
  exactly on beat 2 moves by ticksPerBeat/32. Beat-4 snares are not moved.
- Metadata `drum_idioms = mg-2071-v1` for both presets; nothing for other presets.
- Tests: `backlog.cap_0477a.ac01_trap_hihat_roll_at_transition`, `backlog.cap_0477a.ac02_lofi_swing_ratio`,
  `backlog.cap_0477a.ac03_lofi_late_beat2_snare` (program `drum_idioms_check ac1|ac2|ac3`, PASS on "drum_idioms_check acN: OK").
