# Contract: E44 engine families (MG-897)

Fixed 2026-12-06 before any E44 run. The families are defined by rules over registry facts only (track role, the
registered roles of each engine, engine ids, enabled state and the MG-636 `fallbackChain` order); no metric value, no
output feature and no listening target was consulted, and no rule maximises or targets a measured property (lead
decision on the owner's "Want 480"; research's binding rules of 2026-12-06). After any E44 output no family is
chosen, dropped, renamed or replaced and no rule changes; a change needs a registered deviation.

## Families

Each rule is applied per ENGINE cell, using the role of the cell's track and the cell's declared engine.

- `declared`: the song as written. Every cell keeps the engine its plan declares. This is the default: no option and
  `--engine-family declared` give output byte-identical to the build before MG-897 (the 120 realisations of MG-801).
- `primary`: the engine is replaced by `fallbackChain(role)[0]`.
- `alternate`: the engine is replaced by `fallbackChain(role)[1]`.
- `contrast`: the engine is replaced by the first engine, in ascending id order over the enabled engines of the
  built-in registry, whose registered roles include the track role and that is neither `fallbackChain(role)[0]`, nor
  `fallbackChain(role)[1]`, nor the cell's declared engine.

Common rules:

- A cell stays declared when the chosen engine equals its declared engine, when the chain has fewer entries than the
  rule needs, or when no engine satisfies the contrast rule. Such cells are counted per family and per song; they are
  never dropped or re-picked.
- The substitute keeps only the cell parameters it declares, each clamped to its declared range (the MG-636 fallback
  rule). If the substitute fails in a section, the MG-636 per-section fallback fires as for any engine, announced as
  `mgl.compile.engine_fallback`; those cells are counted per family and per song.
- Scope: theme and phrase cells (THEME, PHRASE) are untouched, so authored material is identical across families; their
  count is reported per song. Harmony, form, tempo, key, patches and every other plan field are unchanged.
- Engine mode is always `default` for E44 (never `boundary-aware`); shipped humanize and groove apply unchanged; the
  same briefs and the 5 frozen seeds apply to every family.
- The result names the family (and the seams block, where one is printed).

## Derived table (output of the rules at MG-897, for reading; the rules are the contract)

Derived 2026-12-06 from the registry listing (`midigenesis strategies --role <role>`, ascending id, enabled engines)
and `fallbackChain`. Contrast shows the first candidate and, after "/", the one used when the declared engine is the
first candidate. "declared" means the cell stays declared (counted).
MG-1546 (2026-12-21) added two strategies each for winds, brass and guitar: their second candidate was "declared" before.

| role | primary | alternate | contrast |
|---|---|---|---|
| drums | drums_rock | drums_four_on_floor | drums_ambient_pulse / drums_breakbeat |
| percussion | drums_rock | drums_four_on_floor | clave_son / pc_breakbeat_variation |
| bass | bass_root_fifth | tresillo_bass | af_ground_bass / bass_arpeggiated |
| lead | contour_arch | chord_tone_weighted | additive_meter_riff / additive_process |
| winds | contour_arch | chord_tone_weighted | ii_wind_breath / ii_wind_runs |
| brass | comp_block | chord_tone_weighted | ii_brass_call_response / ii_brass_chorale |
| guitar | comp_block | chord_tone_weighted | ii_guitar_voicing / ii_picked_guitar |
| other | contour_arch | chord_tone_weighted | declared (no engine registers role other) |
| piano | comp_block | arp_up | at_broken_contrary / at_ostinato_development |
| chords | comp_block | arp_up | at_broken_contrary / at_ostinato_development |
| pad | pad_voice_led | drone_fifths | ambient_texture / ca_rule90_texture |
| strings | pad_voice_led | drone_fifths | cnf_augmentation_canon / cnf_delayed_canon |
| arpeggio | arp_up | arp_down | arp_converge / arp_diverge |

A test recomputes this table from the registry at build time and fails if it differs from the rows above, so a later
registry change cannot silently move a family.

## E44 use

24 R6-004 songs x 5 frozen seeds x 4 families = 480 realisations; the unit is the song (24 clusters; the bootstrap
resamples songs, then realisations within a song); the distinct-realisation count (notes sha256) is reported per
family, with the stays-declared, fallback and theme/phrase cell counts; no exclusions beyond the registered technical
failures. No metric matrix or effective number is computed on R6-004 realisations before the run of record; MG-897's
tests use development fixtures only.
