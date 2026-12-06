# Theory fixtures: constructed labelled passages (MG-725, R6-176)

Contract for the fixtures built by `scripts/experiments/validity.py theory` from the frozen definitions
[theory-definitions.md](theory-definitions.md). Readers: MG-728 (reference checkers, development split), MG-736,
MG-742, MG-753, E51 (test split), E52 (key set and contradictions). Offline, 0 USD; Python with `python -I`, standard
library only.

## 1. Principles

1. **Constructed only.** Every passage is fully determined by its parameters (texture, key, progression template,
   rhythm, plant case and location, seed). Progression templates are generic roman-numeral sequences; no passage is
   derived from an existing piece (`derived_from_existing_piece: false` in every label).
2. **Labels from construction.** The plant operation writes the label (rule, subtype, voices, bar, beat, tick). No
   checker output is ever a label.
3. **Exactly the planted instances.** Every rule passage is checked by an exhaustive detector that applies the frozen
   definitions to the plain note list; if its findings differ from the planted label set (an unplanted instance, or a
   planted one that does not hold), the draw is rejected and the same random stream draws again. `rejected_draws`
   counts these per passage; `search_restarts` counts restarts of the voicing search.
4. **Deterministic.** Each passage has its own `RandomStream(seed)` (xoshiro256**, `scripts/experiments/stats.py`);
   JSON is written with sorted keys, `,`/`:` separators and a final LF; SMF bytes are fixed. Regeneration is
   byte-identical.

## 2. Files

For each passage `<id>` (ids are `[a-z0-9_.-]+`):

| file | content |
|---|---|
| `<id>.mid` | SMF type 1, PPQ 480; track 0: tempo 120 qpm, time signature 4/4, no key signature; tracks 1..n: one per voice in role order, track name = voice name, channel = voice index, velocity 80 |
| `<id>.notes.json` | plain note list `mg.theory.notes/1` (section 3) |
| `<id>.mgl` | MGL plan where expressible (section 4); absent otherwise (`files.mgl: null`, `mgl_reason`) |
| `<id>.label.json` | label `mg.theory.fixture_label/1` (section 5) |

The development split is committed under `tests/r6/theory/fixtures/dev/`. The test split, the key set and the
contradictions are regenerated on demand (`theory generate --split test --out DIR`, writes the same four files per
passage under `DIR/test/`) and pinned by the manifest's group and set hashes (lead decision D8: about 39,000 small files
are not committed).

## 3. Note list `mg.theory.notes/1`

```json
{"schema": "mg.theory.notes/1", "passage_id": "...", "ppq": 480, "meter": [4, 4], "bars": 4,
 "voices": [{"name": "S", "rank": 0, "profile": "fixture.upper", "range": [60, 81],
             "notes": [{"tick": 0, "dur": 960, "pitch": 67}]}],
 "chords": [{"tick": 0, "dur": 960, "roman": "I", "symbol": "C", "root_pc": 0, "pcs": [0, 4, 7],
             "bass_pc": 0, "seventh_pc": null}],
 "phrase_ends": [], "key": {"tonic_pc": 0, "mode": "major"}}
```

Voices are in role order (`rank` 0 = highest); notes per voice are sorted and do not overlap. `chords` is empty for
two-voice and melody-only passages. `key` is the construction key for rule passages (the rules take it as input) and
`null` for key passages and contradictions (there the key is what is being estimated). In the SMF, voice k is track
k + 1 (track 0 holds tempo and meter).

## 4. MGL form

`MGL 1`, `COMPOSITION "<id>"`, `KEY <tonic>_<MAJOR|MINOR>` (rule passages: the construction key; key passages: none;
contradictions: the chord-map key, the declared side), `TEMPO 120`, `METER 4/4`, `SECTION A <bars> BARS`, `HARMONY main
{ ... }` with chord symbols (one or two chords per bar, split evenly), and one `THEME <voice>_LINE { MOTIF ...; RHYTHM
... }` plus `TRACK <voice> { ROLE <role>; THEME <voice>_LINE }` per voice (`R` for rests). Written only when every note
and rest has a plain MGL duration (whole, half, quarter, eighth, dotted, or triplet quarter) and the harmonic rhythm is
one or two chords per bar; otherwise `mgl_reason` is `duration_not_expressible` or `harmonic_rhythm_not_expressible`.

## 5. Label `mg.theory.fixture_label/1`

| field | meaning |
|---|---|
| `schema`, `passage_id`, `split` (`dev`/`test`), `seed`, `kind` (`rule`, `key`, `contradiction`, `worked_example`) | identity |
| `texture` | `two_voice`, `chorale`, `pop`, `melody`, `chords_bass`, `line` |
| `construction_key` | construction key `{tonic_pc, mode}` (mode `major`, `minor`, `dorian`, `mixolydian`) or null; it describes the construction and is not a required output |
| `length_bars` | 2, 4 or 8 |
| `construction` | `background` (progression template, chord romans, rhythm), `plant` (case id, rule, polarity, bar, beat, tick, voices, case parameters) or `key_class` parameters |
| `expected` | list of findings (`mg.theory.finding/1`, `label_source: "construction"`); rule positives exactly one; hard negatives none, except `cad.type` hard negatives, whose one finding is subtype `none` with its `none_reason`; key passages one `key.estimate` entry (all voices, tick 0) whose evidence holds `construction_key`, `construction_reason` and `acceptable` (list of keys). A key result is scored by definitions section 12: correct when its key (or, when tied, any tied key) is in `acceptable`; when `acceptable` is empty only key null is correct |
| `expected_absent` | rule ids that must produce no finding (every applicable rule except the planted one) |
| `rules_not_applicable` | rule ids the passage cannot exercise (no chord map, no phrase end) |
| `hard_negative` | `hn.*` id or null |
| `reading_dependent` | null, `strict` (D1), `upper_step` (D2), `consecutive` (D4), `rest_bridged` (D5), `hc_v7` (V7 ending as a half cadence) or `dc_broad` (V -> IV as deceptive): the reading under which this passage would carry a finding |
| `rejected_draws`, `search_restarts` | generation counters |
| `files` | `{smf, notes, mgl}` file names (`mgl` may be null) and `mgl_reason` |
| `definitions_sha256` | sha256 of the frozen definitions |
| `derived_from_existing_piece` | always `false` |

## 6. Textures and backgrounds

- `two_voice`: U `fixture.upper`, L `fixture.lower`; quarter or half notes from the key's scale (major or harmonic
  minor); no chord map.
- `chorale`: S `fixture.upper`, A `fixture.middle`, T `fixture.low_middle`, B `fixture.lower`; one chord per half note
  (8 chords in 4 bars; cadence passages 7, the last a whole note); all chord pitch classes present, bass on the chord's
  bass pitch class.
- `pop`: M `fixture.upper` (quarter notes, chord tones), C1..C3 `fixture.compass` (block chord per half note), Bs
  `fixture.lower` (chord root per half note).
- Progression templates (major; minor maps I->i, ii->iio, iii->III, IV->iv, vi->VI): `t1` I IV V I vi ii V I; `t2` I vi
  ii V I IV V I; `t3` I V vi IV I ii V I; `t4` I IV ii V I vi IV V. Plants may replace the chords around their location
  (for example V -> I for leading-tone cases, V7 -> I for seventh cases).
- Plant location: drawn by the seed from every grid position the case fits, first and last transitions included:
  two-voice any quarter (beats 1-4) of bars 1-4; chorale and pop any chord change (beats 1 and 3), leading-tone and
  seventh cases from bar 2; chorale and pop `hn.oblique_fifth` on beats 2 and 4 inside a chord span; cadence plants at the phrase end
  (bar 4 beat 1).

## 7. Cases

Positive cases (one planted finding each) and hard-negative cases (no finding of any rule; a `cad.type` hard negative
has only its `none` finding):

| rule | positive cases | hard-negative cases |
|---|---|---|
| vl.parallel_fifths | `pf.step`, `pf.leap`, `pf.compound` (not pop), `pf.crossed` (chorale: signed +7 -> -7, definitions 3c) | `hn.contrary_fifths`, `hn.fifth_to_twelfth_contrary`, `hn.fifths_across_rest`, `hn.oblique_fifth`, `hn.unequal_fifths`, `hn.octave_shift_fifth` (two-voice) |
| vl.parallel_octaves_unisons | `po.octave`, `po.unison_octave` (not pop), `po.double` | `hn.static_doubled_octave` (not pop), `hn.contrary_octaves`, `hn.octaves_across_rest` |
| vl.hidden_outer | `ho.octave`, `ho.fifth` | `hn.hidden_upper_step`, `hn.hidden_lower_step`, `hn.hidden_inner` (not two-voice) |
| vl.voice_crossing | `vc.two`, `vc.long` (two-voice, chorale) | `hn.crossing_one_onset`, `hn.adjacent_unison`, `hn.voice_overlap` |
| vl.spacing_upper | `sp.one`, `sp.run` (chorale, pop) | `hn.spacing_exact_octave`, `hn.spacing_bass_pair` |
| vl.range | `rg.above`, `rg.below` | `hn.range_on_bound` |
| vl.unresolved_leading_tone | `lt.top`, `lt.inner`, `lt.inner_down_not_i` (V -> iii (III), inner voice down 4 to degree 5) (chorale, pop) | `hn.inner_lt_descends` (V -> I), `hn.lt_held_dominant`, `hn.lt_non_dominant` (major keys), `hn.lt_line_ends` (pop: the melody rests at the change) |
| vl.unresolved_seventh | `s7.up`, `s7.leap` (chorale) | `hn.seventh_held_chord_tone`, `hn.seventh_resolved`, `hn.seventh_rising_43` |
| cad.type | `cd.pac`, `cd.pac_appoggiatura`, `cd.iac_top`, `cd.iac_inv`, `cd.iac_vii`, `cd.hc`, `cd.pc`, `cd.dc` (chorale, pop) | `hn.cadence_v7_end`, `hn.cadence_v_inverted_end`, `hn.cadence_v_departure`, `hn.cadence_midphrase` (each labelled `cad.type` `none` with its `none_reason`) |

Pop plants of pair rules use the melody-bass pair (M, Bs); chorale plants use a pair drawn by the seed. Keys are
assigned round-robin over the 24 keys (12 tonics x major, minor); textures round-robin over each case's textures.
Two cases use fewer keys: `hn.lt_non_dominant` the 12 major keys, and `hn.range_on_bound` the keys whose collection
contains a bound of one of the texture's profiles (the bound note must belong to the key). `pf.crossed` draws its chord
pair among the diatonic triads the voice ranges allow.

## 8. Key passages (`kind: key`)

24 cells per class x 6 classes x 3 lengths (2, 4, 8 bars) x 10 variants = 4,320 (test split); the development split
has 1 variant per class and key at 4 bars (144).

| class | cells | construction | label (`expected[0].evidence`) |
|---|---|---|---|
| `K1` clear diatonic | 12 tonics x major, minor | melody (walk on scale degrees ending on 1), block chords and root bass of `I IV V I` (`i iv V i`) repeated, final tonic chord | `construction_key` = the key; `acceptable` = [key] |
| `K2` melody only | same | one voice; walk on scale degrees starting and ending on degree 1; every degree present at 4 and 8 bars, at least degrees 1, 3, 5 and two others at 2 bars | same |
| `K3` bass and chords | same | block chords and root bass of `I IV V I` or `I vi ii V I` (minor forms), final tonic | same |
| `K4` modal | 12 tonics x dorian, mixolydian | melody and chords of the mode only (dorian `i IV i`, mixolydian `I bVII I`), tonic first, last and longest | `construction_key` = {tonic, dorian/mixolydian}; `acceptable` = dorian: [tonic minor, major a whole tone below]; mixolydian: [tonic major, major a fourth above] |
| `K5` relative pair | 12 relative pairs x major-first, minor-first | diatonic collection only, exactly equal total duration on the two tonics, no cadence | `construction_key` null, `construction_reason: "relative_pair"`; `acceptable` = [relative major, relative minor] (a key is expected; null is wrong) |
| `K6` controls | 12 pentatonic + 12 chromatic | pentatonic: the 5 pitch classes of the major pentatonic on the tonic with exactly equal durations; chromatic: all 12 with exactly equal durations, starting on the cell's pitch class | pentatonic: `construction_key` null, `construction_reason: "pentatonic"`, `acceptable` = the 6 keys whose collection contains the 5 pitch classes (a key is expected); chromatic: `construction_key` null, `construction_reason: "flat_distribution"`, `acceptable` = [] (only key null is correct) |

Construction checks (re-run by the manifest check from the notes): every pitch class is in the class's collection
(major scale; harmonic-minor collection = natural minor plus raised 7th; mode; diatonic; pentatonic); K2 degree
coverage; K5, K6 exact duration equalities; K1, K3, K4 final chord root = tonic.

## 9. Contradiction cases (`kind: contradiction`)

24 keys x 4 cases x 3 lengths x 2 variants = 576 in the test split (development: 24, one per key at 4 bars with the
case cycling), outside the 4,320. Notes of a K1 passage in key X; chord map of the same harmonic rhythm in
another key Y: `contradiction.step` (Y = X + 2 semitones, same mode), `contradiction.relative` (X major: its relative
minor; X minor: its relative major), `contradiction.parallel` (same tonic, other mode), `contradiction.fifth` (the
dominant key, same mode). Label: `notes_key` X, `chord_map_key` Y; `expected[0]` is the `key.estimate` of the notes
(X). The chord map's chords are checked to be the same romans realised in Y.

## 10. Worked examples (`kind: worked_example`, development split)

Every worked example of the definitions with notes (3a, 3b and its contrary alternative, 3c, 3d, 4a, 4b, 5a, 5b, 6a,
6b, 7a, 7b, 7c, 8a, 9a-9f, 10a-10c, 11a-11g) is a development passage with its stated findings as the label, so a
checker can be tested on the hand-worked cases. The key worked examples (12a-12d) are recomputed by the definitions
check.

## 11. Splits, seeds and counts

- Seed of a passage = 20261203 x 10^6 + split offset (development 0, test 500,000) + its index in the split.
- Test split: 240 positives and 240 hard negatives per rule (cases round-robin), 4,320 key passages, 576
  contradictions. Development split: 12 positives and 12 hard negatives per rule (every case at least once), 144 key
  passages, 24 contradictions, the worked examples.

## 12. Manifest `tests/r6/theory/fixtures/manifest.json`

`mg.theory.fixture_manifest/1`: `definitions` {path, sha256} (written first, before any fixture: the freeze),
`generator` {path, sha256} (informational), `seed_family` 20261203, `seed_offsets`, `counts` (per split, rule,
polarity, case; key class and length; contradiction case), `dev.files` {relative path: sha256} and `dev.set_sha256`,
`test.groups` {group id: {passages, sha256}} and `test.set_sha256`. A set hash is the sha256 of the sorted lines
`<relative path> <sha256>\n`. Groups: `rule/<rule_id>/<pos|neg>`, `key/<class>/<bars>`, `contradiction/<case>`.

## 13. Commands and tests

- `python -I scripts/experiments/validity.py theory generate --split dev|test --out DIR`
- `python -I scripts/experiments/validity.py theory write-manifest` (authoring only)
- `python -I scripts/experiments/validity.py theory check-definitions [--self-test]` -> CTest
  `governance.r6_theory_definitions_frozen` (prints `theory definitions frozen: OK`)
- `python -I scripts/experiments/validity.py theory check [--self-test]` -> CTest
  `governance.r6_theory_fixtures_manifest` (prints `theory fixtures manifest: OK`)
- CTest `core.r6_theory_fixtures_load` (mg_core_tests `r6_theory_fixtures_load_check`): loads every committed
  development passage through the core SMF reader, MGL compiler and JSON parser.

Failures the checks must report: a definitions byte change; a label whose expected finding differs from its
construction parameters; a rule with no hard negative (or fewer than 200 positives or negatives in the test split); a
named near miss missing from a split; a changed, missing or unlisted fixture file; a key label inconsistent with its
notes; a passage with an unplanted instance.
