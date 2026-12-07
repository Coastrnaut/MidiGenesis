# Human-referenced style bands (MG-661, R6-049)

Theme T12 (selection and metric honesty). Informs paper reasons C15-R1, C16-R2, C16-R4, C13-R2 and C15-R3; moves no
claim reason. Offline, 0 USD; no literature search, download or reading beyond the verified lit records.

## Reference set

The frozen file [style-bands-sources.json](style-bands-sources.json) (schema `mg.style_bands_sources.v1`, frozen
2026-12-04 in the feature's plan commit, before any code) lists every verified link of
`docs/lab/paper/evidence/literature/C13.json`, `C15.json` and `C16.json` whose finding quotes numbers (the finding text contains a
digit): 52 sources, keyed `<claim reason>:<work_key>`, each with the finding copied verbatim as `quote`, the `locator`
(page, section or table), the lit record path and the record's cache sha256. Quotes, locators and hashes were re-copied on 2026-12-04 after the research
RP-176 record fixes; the source list, mapping table and result did not change. Later drift of a literature-only
source is a WARN line of the governance check (re-copy the snapshot); drift of a band's source fails it.

## Matching rule and mapping table

A band exists only when a mapping row maps the source's own measure to a registry metric with `definition_match:
true`: the same numerator, denominator and note population as the registry formula. Corpus or style differences do not
matter (bands are per style). Duration versus count weighting, melody versus all tracks, on-beat versus all onsets,
exact versus similarity-based repetition and expert functional annotation versus pitch-class membership are mismatches.

| Source | Measure | Registry metric | Match | Why not |
|--------|---------|-----------------|-------|---------|
| C15-R1 Choi et al. 2021 | chord tone ratio (71.42% human) | song.melody_chord_tone_time | no | duration-weighted, source counts notes |
| C15-R1 Choi et al. 2021 | chord tone ratio | song.melody_strong_beat_chord_tones | no | strong beats only |
| C15-R1 Choi et al. 2021 | chord tone ratio | harmony.chord_tone_ratio | no | on-beat notes of every pitched track |
| C15-R1 Yeh et al. 2021 | chord tone to non-chord tone ratio | harmony.chord_tone_ratio | no | ratio CT/NCT; no human value quoted |
| C15-R1 IPSJ 2026 | non-chord tone share (expert annotated) | harmony.chord_tone_ratio | no | functional annotation, all note events |
| C15-R1 IPSJ 2026 | non-chord tone share (expert annotated) | harmony.chord_tone_duration | no | counts events, metric weights time |
| C15-R3 Dai et al. 2020 | repeated melodic phrase coverage (50-90%) | form.repeated_block_coverage | no | melody phrases by similarity vs exact bar blocks of all tracks |
| C15-R4 Music Perception 2021 | crossing proportion between two streams | voice.crossing_rate | no | two orchestral streams; only test statistics quoted |
| C15-R1 TISMIR | melodic anchoring index | none | - | no registry metric |
| C13-R2, C15-R3 | structureness indicator (SI-short, SI15) | none | - | no registry metric |
| C16-R2 | cross-track beat synchronisation | none | - | no registry metric |
| C16-R4 Weimar Jazz Database | swing ratio | none | - | no registry metric |
| C16-R4 ballroom, Hindustani | tempo ranges, tempo classes | none | - | tempo is a genre profile target, not a registry metric |
| C15-R3 Dai et al. 2020 | share of sections repeating the previous | none | - | no registry metric |

## Result

No quoted measure matches a registry metric definition, so the production band set is **empty** and all 52 sources
have status `literature-only, not transcribed`. Nothing is invented to fill the gap: a style-band diagnosis of any song
reports "no human-referenced band for style ..." and the genre specialist adds no band target.

The machinery is live and tested with planted band files (`tests/fixtures/r6_style_bands/`, labelled "planted test
data, not a reference"): a band file is refused as a whole with `style_band.bad_file` when it is not valid JSON or has
the wrong schema; otherwise each band is checked in this order and refused on the first failure:

| Code | Condition |
|------|-----------|
| style_band.missing_citation | empty source key, measure, quote or locator |
| style_band.source_not_listed | source not in the frozen reference list |
| style_band.unmapped_measure | no mapping row for (source, measure, metric) |
| style_band.measure_mismatch | mapping row with `definition_match: false` |
| style_band.bad_range | not 0 <= low <= high <= 1, or unregistered metric |
| style_band.duplicate | second band for the same style and metric |

## Diagnosis and soft ranges

The diagnosis reports, per accepted band of a style, value, band, status (below, within, above, unknown), the relative
distance outside the band, the soft penalty `min(1, distance / 0.25)` and the citation, always with the labels
"soft reference, not quality" and "loop-vs-form discrimination: unvalidated".

The genre specialist treats every range as soft: tempo and harmonic rhythm (as before), the style-metric ranges (now
with relative deviation and soft penalty, info findings marked "soft target") and band targets (`band:<metric id>`,
advisory, sourced by the band's citation). The review JSON flags each target with `soft`; meter, key mode, roles and
engines are categorical (`soft: false`). No range ever produces an error or a refusal.

## Checks

- `core.r6_style_bands`: the frozen file equals the built-in table; planted refusals in order; lookups; diagnosis.
- `core.r6_genre_soft_ranges`: soft deviation and penalty, flags, band targets inside, 5% and 100% outside.
- `governance.r6_style_band_sources`: frozen file vs the lit records (quotes, locators, completeness), the registry and
  the C++ table; band numbers equal the quoted numbers divided by the scale; self-test on mutated copies.

## Follow-up proposal (not this feature)

A registry metric counting melody notes whose pitch class belongs to the chord sounding at their onset (all onsets,
melody tracks) would match Choi et al. 2021 exactly and make its human value (71.42%, a point, not a range) the first
transcribable reference. That needs a new MG id; the mapping table would get a new row with `definition_match: true`
only after the metric exists.
