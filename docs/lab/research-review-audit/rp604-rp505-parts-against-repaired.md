# RP-604 and RP-505: do parts fit each other better than parts paired at random?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than another.
Nothing was listened to. A metric says nothing about quality. The part up to "Results" was written before the first real
result (2026-12-22, 16:20 EST).

## Questions

- **RP-604, part 1.** For each cross-part metric of the product: does the real pair of parts score differently from the same
  pair after one part is swapped for the same role's part from elsewhere?
- **RP-604, part 2.** Bass with the kick as a guide against bass without it, with and without humanizing.
- **RP-505.** Per song: notes outside the instrument's range, crossings, the lead inside the accompaniment, blank bars; with
  and without register limits.

## Programs and inputs

- Drop `build-proto-a9fe87a1e0` (not gated). All copies match its SHA256SUMS. `midigenesis.exe`
  `6bb82e9b845e34388f433646a1eebac745e00b8ff427fe6e361e98ca564517d8`, `midigenesis_ws.exe`
  `1de19ec2948aa868e56053ba4ee17fe51eb1680280fc5b95ad1533b63e55c043`.
- 28 plans: `tests/fixtures/r6/main/songs/main-NN.mgl` (24) and `docs/lab/ep-pilot/01..04*.mgl` (4). Their sorted sha256 list has
  sha256 `de75670fc0c8289a2dd78a9d777a69b50dfd50395436b04f4e39370ad734f399`. All are compiled at seed 1.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-9/`. One program at a time, 120 s limit, no batch while QUIET exists.

## Part 1: how pairs are drawn (fixed)

1. A *part* is all tracks of one role, merged into one: drums, bass, lead, and chords (piano, pad, chords, arpeggio).
2. Each metric is read from a song that holds **only the two parts of the pair** (chord map, key, sections and tempo stay), so
   no third part can move the value. KB: drums and bass, the bass is swapped. MB: bass and lead, the lead is swapped. MC:
   chords and lead, the lead is swapped. Notes end at the end of their section, in the real pair too.
3. **Baseline O (other song).** Each of 40 draws picks one other song of the same metre that has the part. Every section in
   which the part plays gets a random section of that song in which the part plays, of the same number of bars; if there is none, any
   such section, cut or repeated from its start. A song counts when at least 5 songs can give the part. This leaves out
   main-11 and main-12 (6/8).
4. **Baseline W (within the song).** The same, but from the other sections of the same song. A song counts when the
   part plays in 2 or more sections. There are few different draws, so only the median is read here.
5. Key: the note keeps its scale degree, and the tonic moves the shorter way (-6 to +5 semitones). So a swapped part fits
   the new key and keeps its own register, but does not know the new chords. Tempo: ticks are kept, the song's tempo rules.
6. Random numbers: Python `random.Random("rp604:SONG:PART:BASELINE:DRAW")`. Cases are songs, not pairs.

**Metrics and the direction that means "fits better"**, from the catalogue (`studio metrics card --all`):

| Pair | Higher | Lower |
| --- | --- | --- |
| KB | groove.kick_bass_alignment, groove.onset_collision_density, rhythm.cross_track_beat_sync, texture.onset_alignment_excess, groove.accent_agreement, groove.complementary_coverage; bass on the chord map: harmony.chord_tone_ratio, harmony.chord_tone_duration | |
| MB | the second to fourth of these, voice.outer_contrary_motion; lead on the chord map: song.melody_chord_tone_time, song.melody_strong_beat_chord_tones, harmony.melody_onset_chord_tone_ratio, harmony.melodic_anchoring_index | harmony.dissonance_rate, arrangement.register_collisions, voice.crossing_rate, texture.pitch_range_overlap, voice.parallel_perfect_rate_v2 |
| MC | groove.onset_collision_density, texture.onset_alignment_excess, groove.complementary_coverage | harmony.dissonance_rate, arrangement.register_collisions, voice.crossing_rate, texture.pitch_range_overlap |

Left out: groove.timing_deviation and rhythm.cross_track_beat_dispersion (plans have no timing deviation, both are 0) and
second versions that read these songs in the same way.

**Rule.** Per metric: in how many songs is the real pair beyond the median of its draws, and beyond at least 95% of them (O only),
in the named direction? Exact 95% interval. A tie is not "beyond". A song counts when at least 20 of 40 draws have a value.
*Separates*: the lower end for "beyond the median" is above 0.5. *Opposite*: the same for the other side. Else *cannot
separate*. Under 10 songs: *not estimable*. There are 28 lines per baseline, so about one false "separates" or "opposite" is
to be expected.

**What the rules alone give.** (a) The median of baseline O: other parts made by the same rules on the same grid. (b) Do
the engines hear each other? Each plan is compiled again with another drum engine and another lead engine. If bass and chords
keep the same notes, no engine reads another part, and all fit comes from the rules and from what the plan's writer chose.
(c) The product's own baseline (`studio analyze --all`, bars shuffled and turned by sixteenths) is read for KB beside mine.

## Part 2: bass with and without the kick guide

- Presets house, funk, rock, progressive_trance; seeds 1 to 20; without and with `kickBass`; humanized and not: 320 songs.
- `generate` has no switch for humanizing. A `campaign` with population 1 and no generations takes `"humanize": false`. Its file
  equals the `generate` file byte for byte when `evolutionSeed` is the seed (checked on a made-up case; checked again per preset).
- With the guide, the product turns off the bass's timing changes (`src/generators/song.cpp:1237`). So "guided, then humanized in
  time" does not exist here, and I cannot measure it.
- Read: the product's groove.kick_bass_alignment (within 60 ticks); my own copy of its formula, which must agree; the same within 5
  ticks; share of kicks with a bass note; share of bass notes on a kick; mean distance. Re-pairing: the bass of the 19 other seeds.
- Rule, per preset, never pooled: the guide "raises" a value when the lower end for songs with a higher value is above 0.5 of 20.
- **Interlock is not worse than unison.** A bass between the kicks scores 0 in this metric by its definition. Both shares are
  given, and no value is called better.

## RP-505: register limits

- Arm A: the plan as written. Arm B: every `REGISTER low..high` removed; the engine then gets the whole range of its
  instrument (`src/mgl/compiler.cpp:680-688`). Refused plans are listed.
- Notes outside the range: by the product's table for role and program (checked against its hard gate), and by the same
  table for the program alone, because the first uses the role's default when the pair is not listed.
- Crossings: voice.crossing_rate, arrangement.register_collisions (main), texture.pitch_range_overlap, arrangement.role_separation, whole song.
- Lead inside: at a lead onset the highest lead note lies between the lowest and highest sounding note of the other
  pitched parts. A *stretch* is 4 or more such onsets in a row.
- Blank bars: a bar with no sounding note in a section where the plan lets the track play.
- Rule: exact two-sided sign test over songs, ties left out; "limits separate the parts" if register_collisions is higher in B
  with p < 0.05. The other lines are descriptions.
- Pitched percussion: no plan has any, so nothing can be checked.

## Planted failures (all tripped on made-up plans before this commit)

Bass copied onto the kick: alignment 1.0, above 95% of draws in 7 of 7. Bass one sixteenth late: below the median in 7 of
7. Lead a semitone up: all four lead-and-chord metrics below the median in 7 of 7. Swapping a song with itself: no
difference. One note at pitch 20: my count and the product's gate both name 1. One emptied bar: 1 blank bar. Lead two octaves
down: 78 of 86 onsets inside. One register for all: overlap rises from 0 to 0.80. These run again on the real songs.

## Changes from the older protocol (`rp-loop-h.md`)

1. Exact counts of songs instead of bootstrap means; seed 1 instead of the mean of seeds 1 to 3, to keep the number of runs small.
2. Part 2 uses all four arms and seeds as cases per preset; re-pairing by other seeds replaces the 200 shuffles per song.
3. Brief: "about 300 compiles". Here: 28 plans x 3 x 2 runs = 168 compiles, and 16 `generate` runs. The 320 songs of part 2 come
   from 4 program starts per run.

**Seen before this commit:** main-06 was compiled and analysed once to learn the file format (its kick and bass alignment, 0.85, was on
the screen), and one or two songs per preset of part 2 were generated for the byte check. No rule was chosen from them.

**Scripts** (work folder): `songs.py` `8ffdacc2304982baa07a35e56772f95f5d9ca64ab38ec1083f3c52f828d71638`, `pairs.py`
`03642a02da137dbe301cfbccfcdbdda7cff2f6b8b4af4c282d8a8c1984c009d3`, `kick.py`
`55491c7c88dc294a0c7f69b0437a8c71262f171b7b1b1f851598d133593c70ba`, `ranges.py`
`e3ee6d14180a7fe4536c79b65ea90a93b8ccbaa38676418c2896c936e5e985be`, `midi.py`
`7a0994565e488b21634dda13fb5f7b3455ceb4abb043b00c782eb42a5927d3b3`, `common.py`
`b6970736a617b25d1c416b96f268d7749f4d920e03d6791b89f067aad5cd2950`.

## Results (2026-12-22, 16:28 to 16:56 EST)

The protocol was committed at 16:17 EST (the time above is wrong). All 28 plans compiled, with and without limits. The work was done
twice: 518 files compared, 0 different. The planted cases tripped on the real songs too: kick copy 1.0 and above 95% in 18 of
18; bass a sixteenth late below the median in 18 of 18; lead a semitone up below it in 25 of 25 (all four metrics); self-pair equal.

### Part 1, baseline O: only metrics against the chord map separate, plus chords with lead in dissonance
k/n = songs beyond the median in the named direction (exact 95% interval); then songs beyond 95% of draws; then other side / ties.

| Pair | Metric | k/n (interval) | Beyond 95% | Other / tie | Verdict |
| --- | --- | --- | --- | --- | --- |
| KB | chord_tone_ratio | 17/20 (0.62 to 0.97) | 10/20 (0.27 to 0.73) | 2 / 1 | separates |
| KB | chord_tone_duration | 17/20 (0.62 to 0.97) | 7/20 (0.15 to 0.59) | 2 / 1 | separates |
| MB | melody_chord_tone_time | 24/25 (0.80 to 1.00) | 12/25 (0.28 to 0.69) | 1 / 0 | separates |
| MB | melody_strong_beat_chord_tones | 23/25 (0.74 to 0.99) | 10/25 (0.21 to 0.61) | 0 / 2 | separates |
| MB | melody_onset_chord_tone_ratio | 23/25 (0.74 to 0.99) | 12/25 (0.28 to 0.69) | 1 / 1 | separates |
| MB | melodic_anchoring_index | 23/25 (0.74 to 0.99) | 11/25 (0.24 to 0.65) | 2 / 0 | separates |
| MC | dissonance_rate | 25/26 (0.80 to 1.00) | 10/26 (0.20 to 0.59) | 1 / 0 | separates |
| KB | kick_bass_alignment | 7/18 (0.17 to 0.64) | 0/18 (0.00 to 0.19) | 7 / 4 | cannot |
| KB | onset_collision_density; complementary_coverage | 7/20; 7/20 (0.15 to 0.59) | 0/20; 0/20 | 7 / 6; 6 / 7 | cannot |
| KB | cross_track_beat_sync; onset_alignment_excess | 7/20; 3/20 (0.03 to 0.38) | 0/20; 0/20 | 1 / 12; 1 / 16 | cannot |
| KB | accent_agreement | 8/14 (0.29 to 0.82) | 2/14 (0.02 to 0.43) | 6 / 0 | cannot |
| MB | onset_collision_density; cross_track_beat_sync | 14/25 (0.35 to 0.76); 10/25 (0.21 to 0.61) | 3/25; 2/25 | 11 / 0; 12 / 3 | cannot |
| MB | onset_alignment_excess; dissonance_rate | 6/25 (0.09 to 0.45); 17/25 (0.46 to 0.85) | 0/25; 8/25 | 2 / 17; 8 / 0 | cannot |
| MB | register_collisions; crossing_rate; pitch_range_overlap | 0/25 each (0.00 to 0.14) | 0/25 | 1 / 24; 0 / 25; 1 / 24 | cannot |
| MB | parallel_perfect_rate_v2; outer_contrary_motion | 3/22 (0.03 to 0.35); 6/22 (0.11 to 0.50) | 0/22; 1/22 | 12 / 7; 15 / 1 | cannot |
| MC | onset_collision_density; onset_alignment_excess | 12/26 (0.27 to 0.67); 6/26 (0.09 to 0.44) | 4/26; 3/26 | 14 / 0; 6 / 14 | cannot |
| MC | complementary_coverage; register_collisions | 11/26 (0.23 to 0.63); 14/26 (0.33 to 0.73) | 1/26; 1/26 | 9 / 6; 10 / 2 | cannot |
| MC | crossing_rate; pitch_range_overlap | 4/26 (0.04 to 0.35); 9/26 (0.17 to 0.56) | 0/26; 2/26 | 9 / 13; 10 / 7 | cannot |

- **Baseline W: 0 of 28 lines separate.** Most songs are ties. For example, a bass from another section gives the same kick alignment in 19 of 19.
- **Rules alone, rhythm and register:** the bass kept its notes in 27 of 27 songs and the chords in 28 of 28 when drums and lead changed.
  These engines do not read those parts. What rhythm fit there is comes from the shared grid, the rules and the plan's writer.
- **Rules alone, chords:** engines take chord tones by rule, and `FOLLOW HARMONY` moves themes to the chord. A swapped part knows the key, not
  the chords. "Separates" confirms that this rule was kept. It does not show that parts answer each other.
- "Cannot" is not "equal": n is 14 to 26, so a small effect would be missed. It is for the metric audit, no fault of the music.

### The product's own baseline says the opposite for kick and bass
`groove_baseline` calls itself "coordination between parts against chance" (`src/analysis/groove_baseline.cpp:169`). The real pair beats 95%
of its 200 shuffles in **18/19 songs (0.74 to 1.00)**; in my baseline O it is 0/18. The product shuffles bars and also turns each bar by sixteenths
(lines 50 and 56). **Not planned:** my own copy with the turn gives 18/19; without the turn 5/19 (0.09 to 0.51), with 11 of 19 equal to the
median. So most of its "above chance" comes from the turn, which moves the bass off the beat. It shows a shared grid more than a fit.

### Part 2: the guide raises alignment in all 4 presets; the planned n of 20 was wrong
**The seeds are not separate cases.** Not planned, seen after the result: each preset has one kick pattern at all 20 seeds, and the
unguided, unhumanized bass has one rhythm at all 20. So "20 of 20 (0.83 to 1.00)", which the rule gives for each preset, claims too much. The
honest count is 4 of 4 presets (0.40 to 1.00). Re-pairing by seed swaps in the same rhythm, or nearly, and tests nothing: void.

| Preset (median of 20 seeds) | Alignment, without to with guide | Kicks with a bass note | Bass notes on a kick | Bass notes |
| --- | --- | --- | --- | --- |
| house | 0.371 to 0.772 | 0.429 to 0.858 | 0.326 to 0.701 | 576 to 536 |
| funk | 0.469 to 0.633 | 0.905 to 0.887 | 0.317 to 0.492 | 480 to 303 |
| rock | 0.471 to 0.692 | 1.000 to 0.964 | 0.308 to 0.540 | 896 to 493 |
| progressive_trance | 0.555 to 0.592 | 1.000 to 1.000 | 0.384 to 0.421 | 1152 to 1050 |

- In funk and rock fewer kicks have a bass note with the guide; the value rises because the bass has fewer notes between kicks. A bass
  planted between the kicks scores 0.0, one planted on them 1.0, in 19 of 19 songs. The metric rewards unison; neither is better.
- **Humanizing is invisible to this metric:** 0 of 80 values changed without the guide (mean shift 0.9 to 2.6 ticks, window 60). Within 5
  ticks it lowers 20/20 in rock and trance, 13/20 in funk, 0/20 in house. With the guide nothing moved: the product switches it off there.

### RP-505: by the rule, register limits separate the parts
| Measure (28 songs) | Higher without limits | Lower / same | p | Median with, without |
| --- | --- | --- | --- | --- |
| register_collisions (main) | 24 (0.67 to 0.96) | 0 / 4 | < 0.0001 | 0.095, 0.348 |
| crossing_rate; pitch_range_overlap | 23; 23 (0.63 to 0.94) | 1 / 4; 2 / 3 | < 0.0001 | 0.000, 0.154; 0.088, 0.255 |
| role_separation; lead on top | 1; 5 | 24 / 3; 19 / 4 | < 0.0001; 0.007 | 0.775, 0.417; 0.900, 0.468 |
| lead inside; stretches of 4 or more | 16; 11 | 6 / 6; 3 / 14 | 0.052; 0.057 | 0.000, 0.347; 0, 1 |
| outside range (product table); blank bars | 0; 0 | 0 / 28; 0 / 28 | - | 0, 0; 0, 0 |

- With limits, the lead still lies inside in over half of its onsets in 9 songs (01_ignition 0.90, main-13 and main-15 1.00).
- 13 blank bars in 3 songs, all in written themes: main-13 and main-14 (6 each) and 02_long_watch (1). These themes end in a written rest.
- By the program alone, notes lie outside in main-24 (cello, 38 of 56, down to E1), main-22 (7 of 56) and main-23 (3 of 56).

### Product findings, papers, and what is open
1. `groove_baseline`: for MG-2068 AC-4, swap whole parts from other songs and drop the turn, or say in the note that the turn breaks the grid.
2. The range gate passes a cello at E1: `midigenesis analyze main-24.mgproj` prints `"hardGatePassed": true`. A cello with ROLE BASS falls back to the
   synth bass (`src/theory/voice_counterpoint_instruments.cpp:344-350`). Proposal: name the role default on a pass, or look the program up in any role.
3. A campaign job's `seed` has no effect: seeds 11 and 12 with `evolutionSeed` 1 give one file, `evolutionSeed` 2 another
   (`src/evolution/evolution.cpp:33,248`). `docs/guides/build.md:454` shows both without saying so.

- **Papers:** a word search of `manuscript.md` and `technical-report.md` (kick, shuffle, coordination, alignment, range, collision) found no contradicted sentence.
- **Open:** real-music references for both items (no dataset used); single against several agents (needs a model); guided bass humanized in time;
  pitched percussion; 6/8 in baseline O; whether the bass follows the chord part. One seed per plan; the 27 basses have only 21 different rhythms.
- **Departures.** A first scoring try overlapped with itself and shared files; its scores (`run1`) are void and no table was made from them. `songs.py`
  then got a lock and a check that the scored file is the written one: `70cc21bb90ab440d8ba4a0827de1f20213e4a4db8fe5cecb12591f4da2a62069`. No rule
  changed. `run2` and `run3` are the two runs. In `run2` two programs once ran side by side for about two minutes. 252 compiles, not 168.
  Extra looks: `extra.py` `66e09bc35c4f0c5531401df7da6200ebd55ff339e88b5ea9e85496606616860e`; the pattern counts were typed at the prompt.
