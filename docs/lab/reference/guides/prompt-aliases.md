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
docs/lab/engineering/rounds/round5/research/prompt-aliases.md). A file without a recorded preset is scored with the default profile and the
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
