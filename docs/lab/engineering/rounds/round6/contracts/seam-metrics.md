# Contract: seam metrics (MG-756, R6-014), frozen

The six `seam` metrics measure what happens at each section boundary of a song, on the realised notes. They are
frozen here before any boundary-aware engine (MG-760 / R6-200 melody, MG-766 / R6-201 transitions) started, so E17
(MG-785) can score those engines with measures they were not tuned to. Freeze record:
`seam-metrics.frozen.json` beside this file (sha256 of this file, record time, deviation entries);
`governance.r6_seam_contract_frozen` fails when this file changes without a deviation entry, when an engine feature
started before the record time, or when a generator source refers to the seam functions. Header
`include/midigenesis/analysis/seam_metrics.h`, implementation `src/analysis/metric_seam.cpp` (Qt-free, no I/O,
deterministic). Spec: `specs/756-mg-756-seam-metrics-frozen-before-any-boundary-aware-en/`.

## Conventions followed

The paper outline's reason C02-R3 cites boundary conventions: phrase and section ends in real songs carry long notes
(van Kranenburg and Karsdorp 2020: a note of at least 1.25 beats among the learned folk-song phrase-end rules), the
tonic at the phrase end (Dai, Yu and Dannenberg 2022: about 35% at phrase ends against 20% elsewhere in POP909) and
cadential V-I harmony (Dai, Zhang and Dannenberg 2020). The seam metrics measure those marks plus the continuity of
pitch, density and harmony across the boundary. They are descriptors, not quality judgements; every card is
`unchecked` (MG-646).

## Boundaries

- Q = ticks per quarter note (the composition's PPQ). The quarter note is the window unit in every metre.
- Section ticks: `[start, end)` with start = tick of the section's start bar and end = tick of its start bar + bars.
- Boundaries: the distinct section start ticks, ascending, without tick 0. A song with fewer than two distinct section
  start ticks has no boundary. The section **before** boundary B is the section that starts last before B (ties: the
  first declared); the section **after** is the first declared section starting at B.
- The final end of the song is not a boundary.

## Per-boundary definitions

Melody = the registry's melody line (all Lead-role tracks merged, else all non-bass theme tracks, else the pitched
track with the highest mean pitch; highest note per onset; MG-617), the same line the interval family reads.
`last_before` = the melody note with the greatest onset in `[start(before), B)`; `first_after` = the melody note with
the smallest onset in `[B, end(after))`.

| id | per-boundary value | unknown (reason) |
|---|---|---|
| `seam.pitch_jump` | abs(pitch(first_after) - pitch(last_before)), semitones | `no_melody_before`, `no_melody_after` |
| `seam.density_step` | abs(a - b) / max(a, b); b = note onsets (all tracks, percussion included, duration > 0) in the bar holding B - 1 divided by that bar's length in quarter notes; a = the same for the bar holding B | `silent_both` (a = b = 0) |
| `seam.harmonic_continuity` | Jaccard similarity of the pitch-class sets of pitched notes (not percussion) sounding at any point of `[B - Q, B)` and of `[B, B + Q)` | `no_harmony_before`, `no_harmony_after` (empty set) |
| `seam.cadence_at_boundary` | subtype PAC, IAC, HC, PC, DC or none from the MG-753 realised-notes cadence checker (`checkCadences`, realised report, MG-736 notes_only key, phrase ends derived from sections) at the phrase end of the section that ends at B (onset of the harmonic span holding B - 1); value 1 for PAC, IAC, HC, PC, DC and 0 for none | the checker's not-applicable reason at that phrase end (`unknown_chord`, `unlabelled_span`, `no_penultimate`, `unknown_phrase_end`) or at rule level (`no_key`, `no_phrase_end`) |
| `seam.closing_long_note` | 1 when last_before lasts at least 1.25 Q (`4 * duration >= 5 * Q`), else 0 | `no_melody_before` |
| `seam.closing_tonic` | 1 when pitch(last_before) mod 12 equals the tonic of the notes_only key, else 0 | `no_melody_before`, `no_key` |

The cadence entry never reads the chord map or the declared key and is never computed by an engine-side rule.

## Song values

For each metric: the mean of its defined per-boundary values (cadence: the share of defined boundaries with a cadence
of type PAC, IAC, HC, PC or DC). Raw = that mean; normalised = min(1, raw / 12) for `seam.pitch_jump`, raw for the
other five (all 0..1). Unknown, never 0, when the song has no boundary (`no_boundary`) or no boundary where the metric
is defined (`no_defined_boundary`). Confidence = min(1, defined boundaries / 4). No weighting by section length.

## Report and output

`seamReport(c)` / `seamReportToJson` (schema `mg.seam_report/1`, sorted keys): `boundaries` (per boundary: `index`,
`tick`, `bar` (1-based), `section_before`, `section_after`, `values` {id: number or null}, `unknown` {id: reason},
`cadence_subtype`), `song` {id: {value, raw, unknown, reason, defined}}, `key` (the notes_only key or null),
`cadence_scope`, `cadence_scope_flags`, `consumer_rule`. `midigenesis analyze FILE --all` prints the six ids in
`metrics` and this report as `seams`; `midigenesis_ws studio analyze seeds` lists the six ids. Each value's
explanation lists the per-boundary values (`bar <b>: <value | reason>`).

## Consumer rule (MG-753 FR-023, binding)

Boundaries of a song whose realised cadence report scope is `diagnostic_polyphonic` or `diagnostic_unquantised` are
excluded from primaries or reported separately with their counts, never pooled with `declared_voices` or
`monophonic_tracks` boundaries. Every seam report carries `cadence_scope` and `cadence_scope_flags` for that purpose.
At MG-756 all 24 R6-004 songs are `diagnostic_unquantised`.

## Worked example (core.r6_seam_metrics)

4/4, Q = 480. Sections A (bars 1-2) and B (bars 3-4); one boundary at tick 3840 (bar 3). Tracks: Lead melody D5
whole (bar 1), C5 whole (bar 2), A5 half + G5 half (bar 3), G5 whole (bar 4); Pad G3 B3 D4 whole (bar 1), C4 E4 G4
whole (bar 2), F3 A3 C4 whole (bar 3), C4 E4 G4 whole (bar 4); Bass G2, C3, F2, C3 whole notes.

| id | value | why |
|---|---|---|
| `seam.pitch_jump` | 9 (normalised 0.75) | C5 (72) to A5 (81) |
| `seam.density_step` | 1/6 | bar 2: 5 onsets / 4 = 1.25; bar 3: 6 onsets / 4 = 1.5; 0.25 / 1.5 |
| `seam.harmonic_continuity` | 0.2 | {C, E, G} vs {C, F, A}: 1 shared of 5 |
| `seam.cadence_at_boundary` | PAC (1) | V (G B D, bass G) then I (C E G, bass C, soprano C) in the notes_only key C major |
| `seam.closing_long_note` | 1 | C5 lasts 4 quarters |
| `seam.closing_tonic` | 1 | C5 is the tonic of C major |

Replacing the declared chord map of section A by IV then ii leaves every value unchanged.

## Changes

Any change to this file after its freeze record needs a deviation entry in `seam-metrics.frozen.json` (date, reason,
old, new, e17_reference) and the matching deviation in E17's results folder.

## Privacy and network

Pure functions over a composition: no file, network or provider access, 0 USD; reports hold musical data only.
