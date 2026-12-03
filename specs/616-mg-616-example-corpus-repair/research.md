# Research: MG-616 Example corpus repair

Sources: research engineering plan EP-6 (`docs/lab/engineering-plan.md`), MCP trial (`docs/lab/mcp-trial.md`), song
trial (`docs/lab/songs/TRIAL.md`), engine cookbook (`docs/lab/engine-cookbook.md`), songs2 notes on bass registers
(`docs/lab/songs2/NOTES.md`), design note `docs/round5/research/song-craft-register.md` (MG-616 row, S120: melodies stay
within a tessitura). No new external sources were needed. All numbers below are symbolic guard readings from
`.autonomy/evidence/MG-616/measure.py` at seed 1 on the Release CLI (raw JSON in `.autonomy/evidence/MG-616/`); nobody
listened.

## R1 Baseline (unrepaired corpus, `before.json`)

Decision: treat the measured baseline, not only the four songs the trial inspected, as the repair list.

- Gate fails on 3 of 9 songs (not 2): `lofi_rain_study` (BASS D1..D3 reaches MIDI 26), `jazz_late_set` (BASS Bb0..Bb2
  reaches 26) and `cinematic_northern_gate` (LOW `bass_pedal` C1..C3 sits on MIDI 24). The default gate checks the
  role's default instrument (`synth_bass` 28..67) whatever REGISTER says (songs2 notes).
- Lead-role tracks above 24 semitones in 7 songs: pop LEAD 36..96, rock LEAD 36..96, house LEAD 43..77, jazz TRUMPET
  36..96, ambient GLINT 37..95, folk WHISTLE 37..95, latin FLUTE 36..96. An engine lead without REGISTER receives the
  whole `synth_lead` range 36..96 (compiler: instrument low/high unless REGISTER is set).
- Two-pitch/trill leads: jazz SAX (`beam_search_melody`, 4 pitches per section, stepwise 0.99, interval entropy 0.18)
  and rock SOLO (`beam_search_melody`, 3 pitches, stepwise 1.0, entropy 0.24).

Rationale: the hard gate and span rule are the acceptance; the baseline shows every song needs at least one change.
Alternatives: repairing only the four trial songs (rejected: five more songs break the rule).

## R2 Registers first (`design-sweep/registers-only.json`)

Decision: give every lead-role engine track a one-octave REGISTER inside its PROGRAM's idiomatic range and keep the
engine when the line is then not degenerate; raise bass floors to E1/F1 (MIDI 28/29) inside `synth_bass`.

With registers only, pop `contour_arch` D4..D5 reaches stepwise 0.52 (from 0.05) and entropy 0.69; house `markov_order2`
F4..F5 0.81/0.54; folk `contour_ascending` 0.64/0.65; ambient `lorenz_melody` A4..A5 0.89/0.31; jazz TRUMPET
`ornamented_phrase` F4..F5 0.83/0.55. All gates pass. Still degenerate: jazz SAX (3 pitches, stepwise 0.99, entropy
0.17) and rock SOLO (6 pitches, stepwise 1.0, entropy 0.25); latin FLUTE `contour_wave` G4..G5 stays leapy (stepwise
0.30).

Rationale: REGISTER is the smallest edit and removes the sweeps. Alternatives: two-octave registers (rejected: the
contour engines fill the register, so a wider register widens leaps again; one octave keeps a singable tessitura).

## R3 Engine choice for the remaining leads (`design-sweep/engine-*.json`)

Six cookbook/trial engines tried on jazz SAX, rock SOLO and latin FLUTE with the R2 registers (track-level stepwise /
interval entropy / strong-beat chord tones):

| engine | jazz SAX | rock LEAD (SOLO part) | latin FLUTE |
|---|---|---|---|
| antecedent_consequent | 0.33 / 0.78 / 0.53 | 0.35 / 0.84 / 0.88 (0.43) | 0.45 / 0.73 / 0.60 |
| search_cadence_target | 0.95 / 0.44 / 0.90 | 0.56 / 0.76 / 0.92 (0.91) | 0.90 / 0.50 / 0.88 |
| motif_interpolation | 0.54 / 0.59 / 0.52 | 0.41 / 0.76 / 0.76 (0.50) | 0.50 / 0.74 / 0.64 |
| phrase_compound_period | 0.56 / 0.73 / 0.48 | 0.41 / 0.80 / 0.69 (0.53) | 0.69 / 0.64 / 0.54 |
| motif_interval_contraction | 0.40 / 0.77 / 0.49 | 0.35 / 0.81 / 0.82 (0.40) | 0.49 / 0.67 / 0.39 |
| phrase_sentence | 0.58 / 0.73 / 0.52 | 0.45 / 0.77 / 0.74 (0.61) | 0.62 / 0.68 / 0.45 |

Decisions:
- jazz SAX: `search_cadence_target` (cookbook jazz lead shortlist; trial used it for the heads); highest strong-beat
  chord-tone share 0.90 with 8 pitches and entropy 0.44, so no longer a trill. Limit: stepwise 0.948 is near the
  0.95 bound of the degenerate rule (entropy keeps it out); noted for listening.
- rock SOLO (section override): `motif_interpolation`, the engine the MCP trial chose for this SOLO; SOLO stepwise
  0.50, entropy 0.65. CHORUS_C keeps `contour_wave` with the register (track stepwise 0.41).
- latin FLUTE: `search_cadence_target` (stepwise 0.90, entropy 0.50, chord tones 0.88) instead of the leapy
  `contour_wave`.
- folk WHISTLE: REGISTER D5..D6 (tin whistle register in D; `design-sweep/folk-whistle-D5-D6.json`: stepwise 0.68,
  entropy 0.60) instead of A4..A5.

Alternatives: one engine for all three (rejected: corpus teaches variety); `antecedent_consequent` (rejected: highest
leap share on these songs).

## R4 Out of scope, recorded

- Pop HOOK theme (3/2-bar theme over a 4-bar loop, strong-beat chord tones 0.49) stays as written: MG-620 measures its
  harmony-following option on the pinned pre-repair copy.
- Lofi MELODY copied verbatim B1 to B2 (trial) is not a gate/range/degenerate failure; unchanged.
- Accompaniment REGISTERs: superseded by R5 (MG-619 lint merged during this feature; lead asked for a lint-clean
  corpus).
- `docs/benchmarks/perf-baseline-v1.json` times compiling `jazz_late_set.mgl`; the SAX engine change alters that
  workload (no hash pinned there).

## R5 Lint-driven accompaniment registers (after MG-619 merged; `.autonomy/evidence/MG-616/lint-*.txt`, `collsweep.py`)

Decision: give every melodic engine track a two-octave REGISTER below or around the lead so lint reports no register or
band finding, then tune with whole-mix collisions (lab `collide.py`) because a lead moved into the middle register can
sit on the comping part.

- First pass (bands chosen from the lint hint): jazz collisions 0.10 -> 0.30, latin 0.09 -> 0.17, rock 0.04 -> 0.06.
- Tuning: jazz PIANO F2..F4 with SAX D4..D5 (0.13), latin FLUTE A4..A5 (0.08), rock GUITAR E2..E4 (0.01). Final:
  every song's collisions fall or rise at most 0.03 (jazz). Comping engines voice near the top of their register, so
  the register top sets where the chords sit.
- Remaining lint: 19 `lint.theme.*` warnings on the pop, cinematic, folk and lofi themes (bar sums, a bar-line
  crossing, loop/section length and strong-beat chord tones). Kept: rewriting melodies is outside the repair; MG-620
  adds harmony-following themes. Exercises other than ex11 keep 11 findings (not repaired).

Alternatives: `REGISTER A0..C8` (the default range) silences the lint with identical bytes (rejected: it games the
rule); muting the pop PAD where KEYS plays (rejected: removes texture the song plans).
