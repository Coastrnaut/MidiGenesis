# Contract: E44 engine families (MG-897)

Fixed 2026-12-06 before any E44 run and without computing or looking at any metric value on any realisation (lead
decision, approved by the lead on the owner's "Want 480", reversible only before the first E44 output). After any E44
output no family is chosen, dropped, renamed or replaced, and no engine in the table below changes; a change needs a
registered deviation. The four families are `declared`, `primary`, `alternate` and `contrast`.

## Rule

- `declared`: every cell keeps the engine its MGL plan declares (`ENGINE`). This is the default; no option and
  `--engine-family declared` give byte-identical output to the build before MG-897.
- `primary`, `alternate`, `contrast`: every ENGINE cell's engine is replaced by the engine the table names for the
  cell's track role. Theme and phrase cells (THEME, PHRASE) are untouched. The substitute keeps only the cell
  parameters it declares, each clamped to its declared range (the MG-636 fallback rule); an engine failure still falls
  back per section through the MG-636 chain with the announced warning `mgl.compile.engine_fallback`.
- `primary` and `alternate` are the first and second engine of each role's MG-636 fallback chain at this build; the
  table is the contract, not the chain: a later change of the chain does not change the families (a test pins both
  equal at MG-897).
- Engine mode is always `default` for E44 (never `boundary-aware`); shipped humanize and groove apply unchanged; the 5
  frozen seeds of the run apply to every family.

## Table (track role -> engine)

| role | declared | primary | alternate | contrast |
|---|---|---|---|---|
| drums | plan | drums_rock | drums_four_on_floor | drums_half_time |
| percussion | plan | drums_rock | drums_four_on_floor | drums_ambient_pulse |
| bass | plan | bass_root_fifth | tresillo_bass | bass_walking |
| lead | plan | contour_arch | chord_tone_weighted | contour_wave |
| winds | plan | contour_arch | chord_tone_weighted | contour_wave |
| other | plan | contour_arch | chord_tone_weighted | contour_wave |
| brass | plan | comp_block | chord_tone_weighted | comp_comping |
| guitar | plan | comp_block | chord_tone_weighted | comp_comping |
| piano | plan | comp_block | arp_up | comp_broken |
| chords | plan | comp_block | arp_up | comp_broken |
| pad | plan | pad_voice_led | drone_fifths | pad_evolving_sparse |
| strings | plan | pad_voice_led | drone_fifths | pad_evolving_sparse |
| arpeggio | plan | arp_up | arp_down | arp_updown |

Every engine named is registered in the built-in generator registry at MG-897 (checked by a test). The contrast
column takes, per role, a registered engine of the same role that is in neither fallback position.

## E44 use

24 R6-004 songs x 5 frozen seeds x 4 families = 480 realisations; the unit is the song (24 clusters; the bootstrap
resamples songs, then realisations within a song); the distinct-realisation count (notes sha256) is reported per
family; no exclusions beyond the registered technical failures. No metric matrix or effective number is computed on
R6-004 realisations before the run of record; MG-897's tests use development fixtures only.
