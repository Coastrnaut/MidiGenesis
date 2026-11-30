# Data model: MG-260

`HarmonicSettings { std::vector<int> tensions; }` — sorted unique intervals 0..11 above the chord root treated as chord tones. Default empty. From metadata `analysis.tensions` (comma separated; malformed or out-of-range entries ignored).

Family `harmony.ext`, category harmony, version 1.

| id | kind | raw units | normalized | unknown when | overlap |
|---|---|---|---|---|---|
| harmony.chord_tone_duration | conformance | share of sounding time | raw | no chord map / no overlap | shared-input: harmony.chord_tone_ratio |
| harmony.accented_nct_resolution | conformance | share of accented NCTs | raw | no chord map / no accented NCT with a following note | shared-input: harmony.chord_tone_ratio |
| harmony.change_rate | descriptor | changes per bar | min(1, raw/4) | no chord map | independent |
| harmony.common_tone_retention | descriptor | share of pitch classes | raw | < 2 merged chords | independent |
| harmony.progression_entropy | descriptor | bits | raw/log2 12 | < 2 merged chords | independent |
| harmony.cadence_coverage | conformance | share of phrase ends | raw | no phrase end with two merged chords before it | shared-input: harmony.cadence_strength |

Merged chord: consecutive chord events with equal root pc and pitch-class set; end = max end.
