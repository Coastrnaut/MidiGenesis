# Data model: MG-265

Notes considered: duration > 0. Pitched = track role not Drums/Percussion (same rule as `isPitched`), pitch
0..127. Interval of a note = [start, start + duration). Family `texture`, category arrangement, version 1,
kind descriptor.

Sounding segment: maximal span between consecutive pitched note boundaries; d = distinct pitches sounding,
o = distinct octave bands (pitch div 12) sounding; active segments have d > 0; T = total active time.

Beats: for bar b = 0, 1, ...: start barToTick(b), length ticksPerBeat(b), ticksPerBar(b) / ticksPerBeat(b)
beats; beats with start < E, E = max end over all notes (all tracks); at most 65,536 beats.

Density curve: bars 0..B-1 with B = bar of the last onset (all tracks) + 1; density_i = onsets in bar i /
(ticksPerBar(i) / ppq).

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| texture.polyphony_mean | sum(d x len) / T | pitches | (raw-1)/7 | no pitched note | shared-input: arrangement.polyphony | min(1, pitched notes/64) |
| texture.polyphony_variance | sum(len x (d - mean)^2) / T | pitches^2 | raw/4 | no pitched note | shared-input: texture.polyphony_mean | min(1, pitched notes/64) |
| texture.empty_beat_rate | beats overlapped by no note / beats | share | raw | no note | independent | min(1, beats/64) |
| texture.sustained_overlap | distinct pitched onset ticks t with a pitched note start < t < end / distinct pitched onset ticks | share | raw | < 2 distinct pitched onset ticks | independent | min(1, onset ticks/64) |
| texture.register_occupancy | sum(o x len) / T | octave bands | (raw-1)/4 | no pitched note | shared-input: pitch.range_semitones | min(1, pitched notes/64) |
| texture.active_track_variance | population variance over beats of tracks with a note overlapping the beat | tracks^2 | raw/4 | no note or < 2 beats | shared-input: arrangement.density_balance | min(1, beats/64) |
| texture.density_arc | Pearson(density_i, sin(pi (i + 0.5) / B)) | -1..1 | (r+1)/2 | B < 3 or zero density variance | shared-input: arrangement.section_contrast | min(1, B/16) |

Style rows (advisory, normalized, uncalibrated): common_practice, pop_rock, electronic x polyphony_mean,
empty_beat_rate, sustained_overlap, active_track_variance.
