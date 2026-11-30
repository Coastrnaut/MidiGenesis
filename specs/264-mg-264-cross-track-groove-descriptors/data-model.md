# Data model: MG-264

Part = track with at least one note of positive duration (index order = track order). Drum track = role
Drums or Percussion, or channel 9. Kick = drum-track note with pitch 35 or 36. Bass = notes of tracks with
role Bass. tol = ppq / 8 ticks (inclusive). Grid = MG-263 sixteenth grid with `rhythmSettingsFrom(c)`.

Family `groove`, category rhythm, version 1, kind descriptor.

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| groove.kick_bass_alignment | (matched kick + matched bass distinct onsets) / (kicks + bass onsets) | share | raw | no kick or no bass onset | independent | min(1, onsets/64) |
| groove.complementary_coverage | (union slots - busiest part slots) / (universe slots - busiest part slots); universe = slots of bars 0..last onset bar | share | raw | < 2 parts, or the busiest part fills the universe | shared-input: rhythm.onset_entropy | min(1, union slots/64) |
| groove.accent_agreement | mean over part pairs sharing >= 3 (meter, slot) keys with variance of Pearson(mean loudest velocity per key) | -1..1 | (r+1)/2 | no qualifying pair | shared-input: rhythm.metric_accent_alignment | min(1, pairs/6) |
| groove.onset_collision_density | slots with onsets of >= 2 parts / occupied slots | share | raw | < 2 parts | shared-input: arrangement.register_collisions | min(1, union slots/64) |
| groove.timing_deviation | mean abs(seconds(a) - seconds(b)) x 1000 over matched pairs (part i < j, each distinct onset of i to the nearest onset of j within tol, earlier on ties) | milliseconds | min(1, raw/30) | no matched pair | shared-input: expression.microtiming | min(1, matches/64) |

Genre targets (normalized, advisory): house, funk, rock, hiphop x 5 metrics, appended to `styleTargets()`.
