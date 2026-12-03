# MG-635 genre presets: conventions and sources

Round 5 research note for MG-635 (research EP-14 in docs/lab/engineering-plan.md; song-craft register row MG-635 in
[song-craft-register.md](song-craft-register.md)). The engineering plan found that none of the 52 genre profiles
covered pop, rock, lofi/hip-hop, R&B or trap. This note lists, for each new preset, every documented convention with
the register source and locator it rests on, or labels it a general practice convention. Every source was verified by
one read-only page fetch on 2026-12-03; full entries are in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (S1250..S1258, plus S1120 and S1121 from MG-613).

The presets are starting points for generation. They do not define a genre, and they make no claim of authenticity
and no listening claim. No artist, song or recording is named in the presets or fixtures, and nothing is imitated or
copied. Sources that analyse named works are cited only for general conventions.

## Sources added (S1250..S1258)

| Id | Source | Verification | Locator | Used for |
|---|---|---|---|---|
| S1250 | Neal (2022), Lo-fi Today, Organised Sound 27(1) | full text | 1. Introduction; 2.1; 3.1 | lofi tempo 60-80 BPM, sparse beats, dry close drums, deliberate imperfection |
| S1251 | Winston & Saywood (2019), IASPM Journal 9(2) | abstract | Abstract | lofi hip hop as a distinct genre |
| S1252 | Frane (2017), Music Perception 34(3) | abstract | Abstract | subtle 16th swing, median about 1.2:1 |
| S1253 | Danielsen et al. (2023), Popular Music 42(1) | full text | "The elastic feel of hip-hop ..."; "Five genres - five ways ..." | elastic or laid-back hip-hop/R'n'B timing (wide beat bins); trap close to quantized |
| S1254 | Hein (2016), NYU Music Experience Design Lab | official page | paragraphs on the skeleton, the doubled tempo, syncopation, triplets | trap at about 70 felt / 140 programmed BPM, snare on beat three, 32nd and triplet hats, no swing |
| S1255 | Duinker (2019), Popular Music 38(3) | abstract | Abstract | trap's sparse, slow beats and the role of triplet rhythms |
| S1256 | Hudson (2023), Current Musicology 109/110 | abstract | Abstract | fixed loops of extended chords with an independent bass |
| S1257 | de Clercq (2017), Music Theory Online 23(3) | full text | paragraphs 1.2, 1.7, 2.3, 2.4, 2.6 | verse, prechorus, chorus, bridge; the chorus thicker and higher |
| S1258 | de Clercq & Temperley (2011), Popular Music 30(1) | abstract | Abstract | IV the most common chord after I, often right before the tonic |

The search found no peer-reviewed analysis of trap beats beyond Duinker's flow study, so the beat conventions come from
a university lab page (S1254), and that limit is recorded. Production blogs and encyclopedia pages were considered and
rejected because they are not authoritative.

## Conventions per preset

| Preset | Convention | Parameter | Source |
|---|---|---|---|
| pop | verse, prechorus, chorus, bridge; chorus thicker | form `intro, verse, prechorus, chorus x2, bridge, chorus, outro`; pad enters in later sections | S1257 (1.7, 2.3, 2.4, 2.6) |
| pop | IV frequent, diatonic major | grammar `pop`, C major, one chord per bar | S1258 (abstract) |
| pop | tempo 96-124 BPM | tempo band | general practice convention |
| pop | repeated hook motif | lead `motif_repetition` | general practice convention |
| rock | verse-chorus with a solo | form with `solo` before the last chorus | S1257 (1.7) |
| rock | IV before the tonic | grammar `pop`, E major | S1258 (abstract); S1121 (corpus record) |
| rock | lead apart from the chords in verses | lead `call_response`, no chord-tone snapping claim | S1120 (abstract) |
| rock | tempo 100-140, live-band spread | tempo band; humanization timing 0.4 | general practice convention |
| lofi_hiphop | 60-80 BPM, sparse beats | tempo 60-84 (default 74); four roles | S1250 (Introduction; 3.1) |
| lofi_hiphop | subtle 16th swing about 1.2:1 | groove `swing_16th` at 0.25 (ratio 1.18:1) | S1252 (abstract) |
| lofi_hiphop | relaxed, off-grid placement | humanization timing 0.5 | S1253 ("The elastic feel of hip-hop") |
| lofi_hiphop | short chord loop | one chord per bar, jazz grammar (seventh chords) | S1250 (3.1: four-chord loop); seventh chords are a general practice convention |
| rnb | loops of extended chords over an independent bass | jazz grammar, one chord per bar, `bi_syncopated_anticipation` bass | S1256 (abstract) |
| rnb | elastic, laid-back timing | groove `laid_back` at 0.25; humanization 0.5 | S1253 |
| rnb | tempo 60-100 BPM; strings in choruses | tempo band; strings enter later | general practice convention |
| trap | about 70 BPM felt, programmed near 140, snare on three | tempo 130-160 (default 140); `drums_half_time` | S1254 |
| trap | triplet figures, no swing | `rg_hemiola` percussion layer; groove `straight` | S1254; S1255 (abstract) |
| trap | close-to-quantized timing | humanization timing 0.1, 4 ticks maximum | S1253 |
| trap | sparse, slow-feeling beats | five sparse roles; two bars per chord | S1255 (abstract) |

## Swing mapping

The `swing_16th` groove delays each even sixteenth by one third of the amount, measured in sixteenth steps. A long
to short ratio of 1.2:1 needs a delay of 0.091 step. At amount 0.25 the delay is 0.083 step, which gives a ratio of
1.18:1, the nearest value on the quarter-step grid that the profile descriptors use.

## Calibrated bands

Each new profile carries calibrated metric bands (`GenreProfile::bands`). For each band, the profile's own default
request was composed with seeds 1..8. The band runs from the lowest observed value minus 0.05 to the highest plus
0.05, clamped to 0..1 and rounded outward to two decimals. Every band metric also appears in the preset's weight
profile. The bands describe synthetic output of this engine, not a corpus. They are neither targets for quality nor
claims about real recordings. The values and raw measurements are in .autonomy/evidence/MG-635/calibration.log, and
the CTest `core.genre_presets` re-measures them on every run.

## Fixtures

tests/fixtures/mgl/genres/<id>.mgl holds one original plan per preset. Each uses the preset's tempo band, metre,
default key and engines; it lints with no errors, compiles and passes the hard gate (CTest `core.genre_presets`).

## Limits

- Abstract-level sources (S1251, S1252, S1255, S1256, S1258) support only the claims stated in their abstracts.
- S1254 is a lab blog post, not peer reviewed.
- No source states a tempo band for pop, rock or R&B; those bands are labelled general practice conventions.
- Prompt aliases ("hip hop", "R and B") are MG-634's scope.
