# Data model: MG-623 Song-level metrics

All values are derived; nothing is persisted. Ticks/bars come from the composition's time map.

## MetricKind
`descriptor` | `conformance` | `guard` (new). Guard: flags a likely problem against the plan or a harmonic
convention; low warns; not a quality score.

## TrackChordFit (per pitched non-drum track with notes, score order)
| field | meaning |
|---|---|
| track, role | track name, role name |
| notes | note count |
| chordToneTime | sum(duration of notes whose pitch class is a chord tone of the chord at the onset) / sum(duration); 0 when total duration is 0 is reported as unknown at song level |
| strongBeatChordTones | chord-tone notes / notes with tickInBar == 0 or (numerator == 4 and tickInBar == 2 * ppq); absent when no strong-beat note |
| inScaleTime | sum(duration in key scale) / sum(duration) |
| low, high | lowest / highest pitch |

Chord at onset: last chord (by start, stable) with start <= t < start + duration. Chord tones: the chord's pitch
classes plus (root + tension) mod 12 for each planned tension (`analysis.tensions`).

## SongSegment
label, startBar, bars, declared. Declared sections (>= 2, start order) or 8-bar blocks from bar 0 up to the bar of
the last onset (a trailing partial block is kept when it has >= 4 bars).

## Song metrics (family `song`, appended after `audio`)
| id | kind | category | raw / normalized | confidence | unknown when |
|---|---|---|---|---|---|
| song.hook_recurrence | descriptor | longform | mean best positional match of the hook in each later chorus, 0..1 | min(1, later choruses / 2) | no chorus, first chorus melody < 4 notes, fewer than two choruses |
| song.hook_distinctiveness | descriptor | longform | 1 - max best match over non-chorus sections with >= 2 melody notes | min(1, hook intervals / 7) | no chorus, short hook, no non-chorus melody |
| song.melody_chord_tone_time | guard | harmony | pooled chord-tone time of melody tracks | min(1, melody notes / 64) | no chord map, no melody notes, zero total duration |
| song.melody_strong_beat_chord_tones | guard | harmony | pooled strong-beat chord tones | min(1, strong-beat notes / 32) | no chord map, no strong-beat melody note |
| song.melody_in_scale_time | guard | melody | pooled in-scale time | min(1, melody notes / 64) | no melody notes, zero duration |
| song.melody_fit_section_min | guard | harmony | min over sections with >= 4 strong-beat melody notes of strong-beat chord tones (first on ties) | min(1, qualifying sections / 4) | no chord map, no qualifying section |
| song.section_contrast | descriptor | arrangement | mean over consecutive measured segments of D(X, Y) | min(1, measured bars / 64) x min(1, pairs / 3) | fewer than two segments with onsets (no sections and < 16 bars) |
| song.energy_curve_fit | guard | longform | 1 - mean abs(norm(plan) - norm(measured)) | min(1, sections / 6) | fewer than three sections, flat plan, no notes |

Segment features: d = onsets (all tracks) / bars; p = mean pitch of pitched onsets (absent if none); a = tracks with an
onset in the segment. D(X, Y) = mean of |dX - dY| / max(dX, dY), min(1, |pX - pY| / 12) (only when both have p),
|aX - aY| / max(aX, aY).

Measured section energy e = (d / max d + mean velocity / 127 + a / tracks with notes) / 3 (mean velocity 0 for a
silent section). norm(x) = (x - min) / (max - min); a flat measured curve normalizes to 0.5.

Melody tracks: MG-617 `melodySource(c).tracks`. Melody line for hooks: `melodyNotes(c)` (top note per onset).
