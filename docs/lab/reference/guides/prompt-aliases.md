# Prompt aliases: which words choose a preset

`midigenesis generate --prompt TEXT`, the simple studio flow and the offline planner read the genre of a description
through one deterministic alias table (MG-634). This page is generated from the actual output of
`midigenesis aliases`; rerun it after changing presets or synonyms.

## How a prompt is read

- Case does not matter. `&` reads as `n` ("R&B" is "rnb", "drum & bass" is "drum n bass"). Every other character
  that is not a letter or digit separates words, so "lo-fi", "Lo Fi" and "LOFI   hip-hop" read the same.
- A phrase matches whole words only: "popular", "rockets" and "trapped" do not match "pop", "rock" or "trap".
- When several phrases match, the one that starts earliest wins; at the same start the longer phrase wins
  ("progressive rock" beats "rock", "deep house" beats "house"). Every other genre that was matched is reported as
  "also matched ... (not used)".
- When nothing matches, the default preset `progressive_trance` is used and this is always announced:
  `notice: no genre word in the prompt matched a preset; using the default preset progressive_trance (see: midigenesis aliases)`.
- An explicit `--preset` (or a style chosen in the studio) always wins; the command line says so
  (`prompt preset: lofi_hiphop overridden by --preset jazz`).

Inspect a prompt without generating:

```text
$ midigenesis aliases --resolve "jazz and rock fusion"
{
 "alsoMatched": [
  "rock"
 ],
 "announcement": "jazz (matched \"jazz\"); also matched: rock (not used)",
 "fallback": false,
 "matched": "jazz",
 "preset": "jazz",
 "words": "jazz and rock fusion"
}
```

## How the key is read

The same prompt compiler reads the key (MG-064, widened 2026-12-03 after research RP-164 X8):

- A key is a note letter A-G at the start of a word, an optional accidental and a mode. Accidentals: `#`, `♯`, `♭`,
  `b` ("Bb", "Eb"), and `sharp`/`flat` written joined, after a space or after a hyphen ("B-flat", "B flat",
  "F-sharp", "F sharp", "C-sharp dorian").
- A full mode word (major, minor, dorian, phrygian, lydian, mixolydian, aeolian, locrian) is read in any case and
  anywhere ("e minor", "E-Flat Minor").
- A bare tonic is a major key: "in E", "in C", "in B-flat", "key of A", "key: G". Short minor/major forms work the
  same way: "in Em", "in F#m", "in D min", "in G maj".
- Bare tonics and short forms need a capital note letter right after "in", "key" or "key of". So "in a dark mood",
  "music in c", "I am" and "in G-funk style" state no key; write "in A major" or "in A" for a key in A.
- When several keys are stated the first is used and the conflict is reported.
- `generate --prompt` always says which key it used, and stores the line as `promptKey` in a `--project` file:
  `prompt key: E major (stated "in E")`, or, when no key is stated,
  `notice: key not stated; using D minor (default of preset progressive_trance)`.

## How the tempo is read

The prompt compiler also reads a stated tempo (MG-064, widened 2026-12-03 after research RP-164 X8):

- A tempo is a number with a 2- or 3-digit integer part (decimals allowed) written with a unit after it: "120 bpm",
  "120BPM", "120-bpm", "~100 bpm", "92 beats per minute", "92 beats a minute"; or after a tempo word: "tempo 140",
  "tempo: 140", "a tempo of about 140", "bpm 92", "BPM: 128". Case does not matter.
- A range is read as its midpoint: "90-100 bpm", "90 to 100 BPM", "tempo 150-170" give 95 and 160 ("90-95 bpm" gives
  92.5). The lower bound must come first, be at least 20, and the upper bound at most twice the lower.
- A number without a unit or tempo word is never a tempo ("808", "1990s", "track 12", "Opus 120"), nor is a number that
  continues a longer one ("1200 bpm") or a metre after "tempo" ("tempo 12/8").
- Tempo words such as "slow", "fast" or "upbeat" are not read: there is no word-to-BPM mapping. Genre words such as
  "downtempo" choose a preset, and that preset's default tempo is announced.
- When different tempi are stated the first is used and the conflict is reported. A tempo outside 40-200 BPM is
  clamped and the line says so.
- `generate --prompt` always says which tempo it used, and stores the line as `promptTempo` in a `--project` file:
  `prompt tempo: 92 BPM (stated "92 bpm")`, `prompt tempo: 95 BPM (stated "90-100 bpm", midpoint of the range)`,
  or, when no tempo is stated, `notice: tempo not stated; using 128 BPM (default of preset progressive_trance)`.
  With `--tempo N` it prints `prompt tempo: ... overridden by --tempo N`.

## Analysis profile

`midigenesis analyze FILE` scores the composite with the project's recorded preset; every one of the 57 presets has a
weight profile (`basis` authored, derived from a related authored profile, or neutral; see
[Why these aliases and profiles](#why-these-aliases-and-profiles)). A file without a recorded preset is scored with the default profile and the
output says so in `profileNote`; an unknown `--weights` name prints `compositeError`.

## Alias table

Origin `id` and `name` come from each preset's id and display name; `synonym` entries are curated everyday words.

| Phrase | Preset | Origin |
|---|---|---|
| 12 tone | `serial_twelve_tone` | synonym |
| 2 step | `uk_two_step` | synonym |
| 8 bit | `chiptune` | synonym |
| alternative rock | `rock` | synonym |
| ambient | `ambient` | id |
| ambient piano | `ambient_piano` | id |
| avant garde | `experimental` | synonym |
| baroque | `baroque_fugue` | synonym |
| baroque fugue | `baroque_fugue` | id |
| bebop | `bebop` | id |
| bluegrass | `bluegrass_breakdown` | synonym |
| bluegrass breakdown | `bluegrass_breakdown` | id |
| blues | `jazz_blues` | synonym |
| blues rock | `rock` | synonym |
| boom bap | `boom_bap` | id |
| boombap | `boom_bap` | synonym |
| bossa | `bossa_nova` | synonym |
| bossa nova | `bossa_nova` | id |
| breakbeat | `breakbeat` | id |
| celtic | `celtic_jig` | synonym |
| celtic jig | `celtic_jig` | id |
| chill out | `downtempo` | synonym |
| chillhop | `lofi_hiphop` | synonym |
| chillout | `downtempo` | synonym |
| chip tune | `chiptune` | synonym |
| chiptune | `chiptune` | id |
| chorale | `chorale` | id |
| cinematic | `cinematic` | id |
| classical | `classical` | id |
| classical aba | `classical` | name |
| cool jazz | `cool_jazz` | id |
| country | `country_shuffle` | synonym |
| country shuffle | `country_shuffle` | id |
| dark ambient | `dark_ambient` | id |
| deep house | `deep_house` | id |
| dnb | `drum_and_bass` | synonym |
| dodecaphonic | `serial_twelve_tone` | synonym |
| downtempo | `downtempo` | id |
| drone | `drone_meditation` | synonym |
| drone meditation | `drone_meditation` | id |
| drum and bass | `drum_and_bass` | id |
| drum n bass | `drum_and_bass` | synonym |
| dubstep | `halftime_bass` | synonym |
| electro | `electro` | id |
| experimental | `experimental` | id |
| film music | `cinematic` | synonym |
| film score | `cinematic` | synonym |
| folk waltz | `folk_waltz` | id |
| fractal | `fractal_lsystem` | synonym |
| fractal lsystem | `fractal_lsystem` | id |
| fugal texture | `baroque_fugue` | name |
| fugue | `baroque_fugue` | synonym |
| funk | `funk` | id |
| funky | `funk` | synonym |
| garage | `uk_two_step` | synonym |
| garage rock | `rock` | synonym |
| generative | `generative_ambient` | synonym |
| generative ambient | `generative_ambient` | id |
| half time | `halftime_bass` | synonym |
| half time bass | `halftime_bass` | name |
| halftime | `halftime_bass` | synonym |
| halftime bass | `halftime_bass` | id |
| hard rock | `rock` | synonym |
| hip hop | `boom_bap` | synonym |
| hiphop | `boom_bap` | synonym |
| house | `house` | id |
| hymn | `chorale` | synonym |
| indie rock | `rock` | synonym |
| irish | `celtic_jig` | synonym |
| jazz | `jazz` | id |
| jazz aaba | `jazz` | name |
| jazz blues | `jazz_blues` | id |
| jazz waltz | `jazz_waltz` | id |
| jig | `celtic_jig` | name |
| jungle | `drum_and_bass` | synonym |
| l system | `fractal_lsystem` | synonym |
| l system fractal | `fractal_lsystem` | name |
| latin jazz | `latin_jazz` | id |
| lo fi | `lofi_hiphop` | synonym |
| lo fi hip hop | `lofi_hiphop` | name |
| lofi | `lofi_hiphop` | synonym |
| lofi hip hop | `lofi_hiphop` | synonym |
| lofi hiphop | `lofi_hiphop` | id |
| march | `march` | id |
| meditation | `drone_meditation` | synonym |
| minimalism | `minimalist_process` | synonym |
| minimalist | `minimalist_process` | synonym |
| minimalist process | `minimalist_process` | id |
| minuet | `minuet` | id |
| minuet and trio | `minuet` | name |
| modal jazz | `modal_jazz` | id |
| modal polyphony | `renaissance_polyphony` | name |
| neo soul | `rnb` | synonym |
| nocturne | `nocturne` | id |
| orchestral | `classical` | synonym |
| outrun | `synthwave` | synonym |
| piano solo | `piano_solo` | id |
| polymetric | `polymetric_additive` | synonym |
| polymetric additive | `polymetric_additive` | id |
| pop | `pop` | id |
| prog rock | `progressive_rock` | synonym |
| progressive rock | `progressive_rock` | id |
| progressive trance | `progressive_trance` | id |
| r n b | `rnb` | synonym |
| renaissance | `renaissance_polyphony` | synonym |
| renaissance polyphony | `renaissance_polyphony` | id |
| retrowave | `synthwave` | synonym |
| rhythm and blues | `rnb` | synonym |
| rnb | `rnb` | id |
| rock | `rock` | id |
| rock and roll | `rock` | synonym |
| rock n roll | `rock` | synonym |
| serial | `serial_twelve_tone` | synonym |
| serial twelve tone | `serial_twelve_tone` | id |
| singer songwriter | `singer_songwriter` | id |
| slip jig | `slip_jig` | id |
| solo piano | `piano_solo` | synonym |
| sonata | `sonata_allegro` | synonym |
| sonata allegro | `sonata_allegro` | id |
| soul | `rnb` | synonym |
| soundtrack | `cinematic` | synonym |
| spectral | `spectral_drift` | synonym |
| spectral drift | `spectral_drift` | id |
| stochastic | `stochastic_sieve` | synonym |
| stochastic sieve | `stochastic_sieve` | id |
| synth wave | `synthwave` | synonym |
| synthwave | `synthwave` | id |
| techno | `techno` | id |
| trance | `progressive_trance` | synonym |
| trap | `trap` | id |
| trip hop | `trip_hop` | id |
| twelve tone | `serial_twelve_tone` | synonym |
| twelve tone serial | `serial_twelve_tone` | name |
| two step | `uk_two_step` | synonym |
| two step garage | `uk_two_step` | name |
| uk garage | `uk_two_step` | synonym |
| uk two step | `uk_two_step` | id |
| waltz | `folk_waltz` | synonym |

Total: 138 aliases.

## Why these aliases and profiles

This section replaces the MG-634 research note. The feature came from the research lead's lab measurements and from
source S313 (visible system status); no new outside source was needed.

| Evidence | What it showed | Limits |
|---|---|---|
| docs/lab/ai-songwriting-agenda.md F1 | `generate --prompt` with "lofi hip hop", "boom bap beat" and "upbeat pop song with a catchy chorus" (seed 1) gave the same 7-track, 160-bar output; "boom bap" did not match the `boom_bap` preset; unmatched prompts fell back without saying so | single probe, seed 1 |
| docs/lab/ai-songwriting-agenda.md F2 | `analyze` scored every piece with the `progressive_trance` profile; `--weights downtempo` printed no composite | single probe |
| docs/lab/paper/handoff.md section 5 item 1 (branch research/paper) | 18 of 24 prose briefs naming a genre silently became progressive_trance; accept criterion: 0 silent fallbacks, the notice names the requested and the used preset | measured before MG-635 added pop, rock, lofi_hiphop, rnb and trap |
| S313 | system status should be visible to the person | general HCI heuristic, not a measurement |

Decisions:

- One table is built from every preset id and display name plus the curated synonyms. The earliest phrase wins, then the
  longer one, and every other matched genre is reported. The fallback stays `progressive_trance`, so prompts without a
  genre keep their output, and it is always announced.
- The announcement says that no genre word matched. It does not name the word the person meant, because the program cannot
  tell which unknown word was a genre ("reggaeton" and "sea" look alike to it). The research criterion asked for the
  requested preset to be named; when a genre has no preset there is nothing to name. This is a recorded deviation.
- Three behaviour changes were intended. "rock" selects the MG-635 `rock` preset, while "progressive rock" and "prog rock"
  still select `progressive_rock`. "waltz" selects `folk_waltz`; it used to set 3/4 on the default preset. Newly matched
  words such as "hip hop", "blues", "country" and "house" follow their preset instead of the default.

| Synonym(s) | Preset | Rationale |
|---|---|---|
| lofi, lo fi, lofi hip hop, chillhop | lofi_hiphop | F1 acceptance word; common spellings of the genre named by the preset |
| hip hop, hiphop, boombap | boom_bap | the catalogue's general hip-hop preset; "lofi hip hop" still wins for lofi (earlier start) |
| hard rock, rock n roll, rock and roll, alternative rock, indie rock, garage rock, blues rock | rock | rock sub-styles closest to the MG-635 rock preset; longer phrases keep "garage" and "blues" from selecting other presets |
| prog rock | progressive_rock | abbreviation of the preset name |
| rhythm and blues, r n b, neo soul, soul | rnb | names of the genre covered by the MG-635 R&B preset |
| trance | progressive_trance | kept from the earlier table |
| retrowave, outrun, synth wave | synthwave | kept / spelling variants |
| dnb, drum n bass, jungle | drum_and_bass | common names of the style |
| halftime, half time, dubstep | halftime_bass | the half-time bass preset is the catalogue's closest |
| two step, 2 step, uk garage, garage | uk_two_step | names of the style |
| 8 bit, chip tune | chiptune | names of the style |
| chillout, chill out | downtempo | names of the style |
| waltz | folk_waltz | the catalogue's general waltz ("jazz waltz" still selects jazz_waltz) |
| bluegrass, celtic, irish, country | bluegrass_breakdown, celtic_jig, celtic_jig, country_shuffle | the single catalogue preset for that tradition |
| bossa, blues | bossa_nova, jazz_blues | short names |
| orchestral, film score, film music, soundtrack, solo piano | classical, cinematic, cinematic, cinematic, piano_solo | kept from the earlier table / variants |
| hymn, fugue, baroque, sonata, renaissance | chorale, baroque_fugue, baroque_fugue, sonata_allegro, renaissance_polyphony | the catalogue preset for that form or period |
| drone, meditation, generative | drone_meditation, drone_meditation, generative_ambient | short names |
| twelve tone, 12 tone, serial, dodecaphonic, minimalist, minimalism, stochastic, fractal, l system, polymetric, spectral, avant garde | experimental presets | short names of the technique each experimental preset is built on |
| funky | funk | adjective form |

These words are left out because they fit several presets: "electronic", "edm", "folk", "latin", "chill", "prog" and
"rap". They use the announced fallback.

**Analysis profiles.** The 57 presets have 15 authored profiles, 36 derived and 6 neutral:

- **Authored** (the 10 historical ones and the 5 from MG-635): `progressive_trance`, `techno`, `ambient`, `synthwave`,
  `classical`, `cinematic`, `jazz`, `progressive_rock`, `piano_solo`, `experimental`, `pop`, `rock`, `lofi_hiphop`, `rnb`
  and `trap`.
- **Derived**: a preset copies the weights and point targets of a related authored profile. Three are chosen one by one:
  `chiptune` from `synthwave`, `funk` from `rnb` and `boom_bap` from `lofi_hiphop`. The others follow their family:
  electronic from `techno`, ambient from `ambient`, classical from `classical`, jazz from `jazz` and experimental from
  `experimental`.
- **Neutral**: the acoustic family has no related authored profile. Its presets (`folk_waltz`, `bluegrass_breakdown`,
  `celtic_jig`, `slip_jig`, `singer_songwriter`, `country_shuffle`) use the common weights every authored profile starts from.

The authored profiles already hold a family's emphasis: groove and repetition for club music, texture for ambient, voice
leading for classical, swing and syncopation for jazz. The derived profiles therefore make no new musical claim. They
are uncalibrated guards, not quality judgements, and every `analyze` output names their basis.
`midigenesis analyze FILE --weights <preset>` prints the basis for one preset.

Limits: there is no fuzzy matching, spelling correction or language model, so misspellings and other languages use the
announced fallback. The table covers the catalogue's presets only. Derived and neutral weights are not calibrated per
preset; that is a follow-up if research measures a need. No listening or human evaluation was performed.
