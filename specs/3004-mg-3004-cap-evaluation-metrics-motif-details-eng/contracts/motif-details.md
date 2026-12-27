# Contract: added fields of `studio melody motifs` (schema `mg.studio.melody_motifs/1`, additive)

Params (added): `start` ("BAR:BEAT", needs `track`), `start_notes` ("4".."8", default "4").

Each motif place (added keys): `first_bar`, `last_bar`, `loop_bars`, `section`, `pickup`, `downbeat_bar` (with pickup).
Each motif (added keys): `relatives` [{kind, semitones | changed_onsets + changed_lengths, start, position, end, note_ids,
first_bar, last_bar, loop_bars, section, pickup, downbeat_bar}], `relatives_truncated`, `static`.
Each ostinato (added): `static`, `first_bar`, `last_bar`, `loop_bars`.
Top level (added, only with `start`): `chosen` {track, start, notes, pitches, static, places, relatives, relatives_truncated}.

Refusals: `studio.usage.params` (start without track, malformed start or start_notes), `studio.usage.start` (no note at the
start, too few notes left), `studio.usage.track` (as today). Every existing key keeps its value; `outcome` still reflects the
discovered motifs only.
