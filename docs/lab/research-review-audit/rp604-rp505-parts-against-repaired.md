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
