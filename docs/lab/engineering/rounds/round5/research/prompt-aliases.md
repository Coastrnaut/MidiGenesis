# MG-634 prompt aliases and analysis profiles: evidence, decisions and limits

Round 5 research note for MG-634 (research EP-13 in docs/lab/engineering-plan.md; song-craft register row MG-634 in
[song-craft-register.md](song-craft-register.md)). No new external source was needed: the feature rests on the
research lead's lab measurements and on S313 (visible system status), already in the register.

## Evidence

| Evidence | What it showed | Limits |
|---|---|---|
| docs/lab/ai-songwriting-agenda.md F1 | `generate --prompt` with "lofi hip hop", "boom bap beat" and "upbeat pop song with a catchy chorus" (seed 1) gave the same 7-track, 160-bar output; "boom bap" did not match the `boom_bap` preset; unmatched prompts fell back without saying so | single probe, seed 1 |
| docs/lab/ai-songwriting-agenda.md F2 | `analyze` scored every piece with the `progressive_trance` profile; `--weights downtempo` printed no composite | single probe |
| docs/lab/paper/handoff.md section 5 item 1 (branch research/paper) | 18 of 24 prose briefs naming a genre silently became progressive_trance; accept criterion: 0 silent fallbacks, the notice names the requested and the used preset | measured before MG-635 added pop, rock, lofi_hiphop, rnb and trap |
| S313 | system status should be visible to the person | general HCI heuristic, not a measurement |

## Decisions

- One table, built from every preset id and display name plus curated synonyms, read with whole-word matching after a
  fixed normalisation (see docs/guides/prompt-aliases.md). Earliest phrase wins, then the longer phrase; every other
  matched genre is reported. The fallback stays `progressive_trance` so that prompts without a genre keep their output,
  and it is always announced.
- The announcement says that no genre word matched rather than naming the word the person meant: the reader cannot
  tell which unknown word was meant as a genre ("reggaeton" and "sea" look alike to it). The research accept criterion
  asks for the requested preset to be named; when the requested genre has no preset there is no preset id to name, so
  this is a recorded deviation.
- Intended behaviour changes: "rock" now selects the MG-635 `rock` preset ("progressive rock" and "prog rock" still
  select `progressive_rock`); "waltz" selects `folk_waltz` (it used to set 3/4 on the default preset); newly matched
  words (for example "hip hop", "blues", "country", "house") now follow their preset instead of the default.

## Curated synonyms and why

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

Words deliberately left out because they are ambiguous across presets: "electronic", "edm", "folk", "latin", "chill",
"prog", "rap". They fall back with the announcement.

## Analysis weights for every preset

Authored profiles (15: the 10 historical ones and the 5 from MG-635) are unchanged. Every other preset copies the
weights and point targets of a related authored profile, chosen by an explicit override first (chiptune from
synthwave, funk from rnb, boom_bap from lofi_hiphop) and then by family (electronic from techno, ambient from ambient,
classical from classical, jazz from jazz, experimental from experimental). Families with no authored analogue
(acoustic) use the neutral profile: the common weights every authored profile starts from, with no genre emphasis.
The authored profiles already encode a family's emphasis (groove and repetition for club music, texture for ambient,
voice leading for classical, swing and syncopation for jazz), so the derived profiles make no new musical claim; they
are uncalibrated guards, not quality judgements, and they are labelled with their basis in every `analyze` output.

Table generated from `midigenesis analyze FILE --weights <preset>` for every preset in `midigenesis presets` order:

| Preset | Family | Basis |
|---|---|---|
| `progressive_trance` | electronic | authored |
| `techno` | electronic | authored |
| `ambient` | ambient | authored |
| `synthwave` | electronic | authored |
| `classical` | classical | authored |
| `cinematic` | classical | authored |
| `jazz` | jazz | authored |
| `progressive_rock` | popular | authored |
| `piano_solo` | classical | authored |
| `experimental` | experimental | authored |
| `house` | electronic | derived:techno |
| `deep_house` | electronic | derived:techno |
| `drum_and_bass` | electronic | derived:techno |
| `halftime_bass` | electronic | derived:techno |
| `breakbeat` | electronic | derived:techno |
| `uk_two_step` | electronic | derived:techno |
| `electro` | electronic | derived:techno |
| `downtempo` | electronic | derived:techno |
| `trip_hop` | electronic | derived:techno |
| `chiptune` | electronic | derived:synthwave |
| `folk_waltz` | acoustic | neutral |
| `bluegrass_breakdown` | acoustic | neutral |
| `celtic_jig` | acoustic | neutral |
| `slip_jig` | acoustic | neutral |
| `singer_songwriter` | acoustic | neutral |
| `country_shuffle` | acoustic | neutral |
| `bebop` | jazz | derived:jazz |
| `cool_jazz` | jazz | derived:jazz |
| `bossa_nova` | jazz | derived:jazz |
| `jazz_waltz` | jazz | derived:jazz |
| `jazz_blues` | jazz | derived:jazz |
| `modal_jazz` | jazz | derived:jazz |
| `latin_jazz` | jazz | derived:jazz |
| `chorale` | classical | derived:classical |
| `baroque_fugue` | classical | derived:classical |
| `minuet` | classical | derived:classical |
| `nocturne` | classical | derived:classical |
| `sonata_allegro` | classical | derived:classical |
| `march` | classical | derived:classical |
| `renaissance_polyphony` | classical | derived:classical |
| `dark_ambient` | ambient | derived:ambient |
| `drone_meditation` | ambient | derived:ambient |
| `ambient_piano` | ambient | derived:ambient |
| `generative_ambient` | ambient | derived:ambient |
| `serial_twelve_tone` | experimental | derived:experimental |
| `minimalist_process` | experimental | derived:experimental |
| `stochastic_sieve` | experimental | derived:experimental |
| `fractal_lsystem` | experimental | derived:experimental |
| `polymetric_additive` | experimental | derived:experimental |
| `spectral_drift` | experimental | derived:experimental |
| `funk` | popular | derived:rnb |
| `boom_bap` | popular | derived:lofi_hiphop |
| `pop` | popular | authored |
| `rock` | popular | authored |
| `lofi_hiphop` | popular | authored |
| `rnb` | popular | authored |
| `trap` | popular | authored |

Counts: 57 presets, 15 authored, 36 derived, 6 neutral.

## Limits

- No fuzzy matching, spelling correction or language model: misspellings and other languages fall back (announced).
- The alias table covers the catalogue's presets only; a requested genre with no preset cannot be named in the notice.
- Derived and neutral weights are not calibrated per preset; per-preset calibration (as MG-635 did for its five
  presets) is a follow-up if the research lead measures a need.
- No listening or human evaluation was performed.
