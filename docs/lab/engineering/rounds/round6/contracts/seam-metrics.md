# Contract: seam metrics (MG-756, R6-014), frozen

The six `seam` metrics measure what happens at each section boundary of a song, on the realised notes. They are
frozen here before any boundary-aware engine (MG-760 / R6-200 melody, MG-766 / R6-201 transitions) started, so E17
(MG-785) can score those engines with measures they were not tuned to. Freeze record:
`seam-metrics.frozen.json` beside this file (sha256 of this file, record time, deviation entries, and from deviation 1
the sha256 of every code file of the measure and of the hand-built fixture reports). `governance.r6_seam_contract_frozen`
fails when this file or a code file of the measure changes without a deviation entry, when the deviation chain is
broken, when an engine feature started before the record time (or has no valid UTC start time), or when an engine,
the MGL compiler or a CLI generation command refers to the seam functions, the cadence checker or the metric registry
(section "Freeze and held-out guard"). Header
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
| `seam.cadence_at_boundary` | subtype PAC, IAC, HC, PC, DC or none from the MG-753 realised-notes cadence checker (`checkCadences`, realised report, theory v1, MG-736 notes_only key, phrase ends derived from sections; voice separation `sep/1` (theory v2 V7, deviation 3): overlapping voice tracks are split into lines before the checker's readings) at the phrase end of the section that ends at B (onset of the harmonic span holding B - 1); value 1 for an authentic or half cadence (PAC, IAC, HC) and 0 for PC, DC and none (deviation 1) | the checker's not-applicable reason at that phrase end (`unknown_chord`, `unlabelled_span`, `no_penultimate`, `unknown_phrase_end`) or at rule level (`no_key`, `no_phrase_end`); `cadence_checker_error` when the checker returns an error (deviation 1) |
| `seam.closing_long_note` | 1 when last_before lasts at least 1.25 Q (`4 * duration >= 5 * Q`), else 0 | `no_melody_before` |
| `seam.closing_tonic` | 1 when pitch(last_before) mod 12 equals the tonic of the notes_only key, else 0 | `no_melody_before`, `no_key` |

The cadence entry never reads the chord map or the declared key and is never computed by an engine-side rule. Each
boundary also reports its `cadence_subtype` (PAC, IAC, HC, PC, DC, none, or null when unknown); E17 reads that
subtype, never the registry song value (deviation log, E17 pre-run note of 2026-12-06).

Cadence theory: the checker implements theory v1 (MG-753 on the MG-725 frozen theory definitions, section 11); the
report states it as `cadence_theory`. A move to theory v2 (MG-874) changes the checker's code and needs a deviation
entry. Deviation 2 (MG-885) moves only the quantisation guard to version 2 (below); the cadence rules stay v1.
Deviation 3 (MG-890) selects the version 2 `sep/1` voice-separation step only; the report states it as
`cadence_voice_separation` ("sep/1"). The cadence rules stay version 1.

## Song values

For each metric: the mean of its defined per-boundary values (cadence: the share of defined boundaries with an
authentic or half cadence, PAC, IAC or HC). Raw = that mean; normalised = min(1, raw / 12) for `seam.pitch_jump`, raw for the
other five (all 0..1). Unknown, never 0, when the song has no boundary (`no_boundary`) or no boundary where the metric
is defined (`no_defined_boundary`). Confidence = min(1, defined boundaries / 4). No weighting by section length.
Registry versions: `seam.cadence_at_boundary` is version 2 (deviation 1 narrowed the counted subtypes), the other
five are version 1.

## Report and output

`seamReport(c)` / `seamReportToJson` (schema `mg.seam_report/2` from deviation 1, sorted keys): `boundaries` (per boundary: `index`,
`tick`, `bar` (1-based), `section_before`, `section_after`, `values` {id: number or null}, `unknown` {id: reason},
`cadence_subtype`), `song` {id: {value, raw, unknown, reason, defined}}, `key` (the notes_only key or null),
`cadence_scope`, `cadence_scope_flags`, `cadence_quantisation_guard` (deviation 2: `v2_onset_pre1`), `cadence_voice_separation` (deviation 3: `sep/1`), `consumer_rule`,
`cadence_theory` and `scored_notes` (deviation 1, schema
`mg.seam_report/2`): per track (in track order) `index`, `name`, `notes`, `identity_sha256` (sha256 of the pitch sequence
in onset order, stable: the same notes in sequence, ignoring onset, duration and velocity) and `notes_sha256` (sha256 of
the `start:duration:pitch:velocity` lines in the same order), plus song-level `identity_sha256` and `notes_sha256` over
the per-track hashes. E17 scores every seam metric on the unhumanised realisation (humanize off, groove 0) and records
these hashes; the runner-side assertion is MG-785's (deviation log, E17 pre-run note on MG-756 M4). `midigenesis analyze FILE --all` prints the six ids in
`metrics` and this report as `seams`; `midigenesis_ws studio analyze seeds` lists the six ids. Each value's
explanation lists the per-boundary values (`bar <b>: <value | reason>`).

## Labels for the boundary-aware arms

`seam.closing_tonic` and `seam.closing_long_note` are **by_construction** for the MG-760 arm: MG-760 is specified to
place closing tones and longer final notes at section ends, which is what these two metrics measure. Wherever they
are shown for that arm they carry the label by_construction, and they are never cited as evidence for it; they are
not E17 metrics. At the freeze no engine or compiler source calls the notes_only key estimator (the governance check
records any later use in its log).

## Consumer rule (MG-753 FR-023, binding)

Boundaries of a song whose realised cadence report scope is `diagnostic_polyphonic` or `diagnostic_unquantised` are
excluded from primaries or reported separately with their counts, never pooled with `declared_voices` or
`monophonic_tracks` boundaries. Every seam report carries `cadence_scope` and `cadence_scope_flags` for that purpose.
At MG-756 all 24 R6-004 songs were `diagnostic_unquantised`, because note ends (not onsets) were off the grid. For
E17 the scope rule is the deviation log's onset-only rule with MG-874 v2 pre/1 snapping. Deviation 2 (MG-885, owner
approved 2026-12-06) implements it: the seam metrics run the MG-753 checker with its version 2 quantisation guard, which
counts a voice note as off the grid only when its onset is farther than PPQ/16 ticks (inclusive window) from every
PPQ/4 and PPQ/6 grid point (the `pre/1` onset snap); note ends never count. The report states the guard as
`cadence_quantisation_guard`. Off-grid note ends alone never put a song out of E17 scope. Under this guard none of the
24 R6-004 songs is `diagnostic_unquantised` (`core.r6_seam_metrics`). Other checker users keep the version 1 guard.
With `sep/1` (deviation 3, MG-890) no report is `diagnostic_polyphonic`; separated tracks are listed in
`separated_tracks` of the cadence report. Research's census (default mode, MG-885 build) had 14 of 24 R6-004 songs
`diagnostic_polyphonic`; the E17 deviation log decides how E17 uses them.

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

## Known limits (stated, not changed)

- `last_before` has no distance limit and uses the written note length: a pickup in the section before lowers both
  closing metrics (red-team m3).
- A note sustained across B counts in both harmonic-continuity windows (m4).
- Density counts every chord note and every drum hit, so a fill moves it by definition (m5).
- No metric has a target band: the registry band is the full 0..1 range (m6, deviation 1 removed the unsourced
  0..0.6 bands of pitch jump and density step).
- Each song has one notes_only key; modulation is not tracked, so closing tonic and the cadence read every boundary
  in the song key (m7).

## Freeze and held-out guard

- Contract: the sha256 of this file is the freeze record's `sha256` until a deviation, then the last deviation's
  `new`. Deviation entries form a chain: entry 0's `old` is the frozen hash and entry k's `old` is entry k-1's `new`.
  Every entry has `date`, `recorded_utc` (ISO-8601 UTC), `reason`, `old`, `new` and `e17_reference` (an existing file
  under docs/lab/, the E17 deviation log or results folder); an entry recorded after MG-760 or MG-766 started needs
  `approved_by` naming the owner.
- Code: the last deviation with a `code` map holds the sha256 (CR removed) of every file of the measure:
  `src/analysis/metric_seam.cpp`, `include/midigenesis/analysis/seam_metrics.h`, `src/analysis/metric_families.h`,
  `src/analysis/metric_interval.cpp` (melody line), `src/analysis/metric_pitch.cpp` (pitched tracks),
  `src/theory/checkers_harmony.cpp` and `include/midigenesis/theory/checkers_harmony.h` (MG-753 cadence checker),
  `src/analysis/key_estimate.cpp` and `include/midigenesis/analysis/key_estimate.h` (MG-736 notes_only key), and
  `fixture_reports_sha256`, the sha256 of the report JSON of the hand-built fixtures of `core.r6_seam_metrics`
  (behaviour freeze). A change to any of them needs a deviation entry with a new code map.
- Start order: `started_utc` of MG-760 and MG-766 must be present, ISO-8601 UTC and later than `recorded_utc`; with a
  full git history the commit that added `started.json` must be later too.
- Held-out guard: engines and the compiler (`src/generators`, `include/midigenesis/generators`, `src/mgl`,
  `include/midigenesis/mgl`) never name the seam functions or ids, a `"seam."` filter, the MG-753 cadence checker
  (`checkCadences`, `checkers_harmony.h`, `classifyCadence`) or the registry entry points (`computeAllMetrics`,
  `computeFamilyMetrics`, `computeExtendedMetrics`, `registryReport`); CLI sources use the seam functions and the
  cadence checker only in the listed analysis commands, with the listed counts. Each pattern has a planted self-test.

## Changes

Any change to this file after its freeze record needs a deviation entry in `seam-metrics.frozen.json` (fields above)
and the matching deviation in E17's deviation log or results folder.

## Privacy and network

Pure functions over a composition: no file, network or provider access, 0 USD; reports hold musical data only.
