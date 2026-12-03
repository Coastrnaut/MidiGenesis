# Data model: MG-635

## GenreBand (new, Qt-free, include/midigenesis/generators/genre_profiles.h)

| Field | Type | Rule |
|---|---|---|
| metricId | string | in `analysis::metricCatalog()` |
| low, high | double | 0 <= low < high <= 1 |
| basis | string | names the calibration seeds (1..8) and any source id |

## GenreProfile (existing) + `std::vector<GenreBand> bands` (appended field)

Empty for the 52 existing profiles; 4..6 bands for each new profile. Existing fields unchanged.

## New profiles (appended, in order)

| id | name | tempo | key | form sections x bars | grammar / bars per chord | groove | roles |
|---|---|---|---|---|---|---|---|
| pop | Pop | 96-124, 112 | C major | 10 x 112 | pop / 1 | straight 0 | drums, bass, piano, pad, lead |
| rock | Rock | 100-140, 120 | E major | 8 x 112 | pop / 1 | straight 0 | drums, bass, guitar, lead |
| lofi_hiphop | Lo-fi hip-hop | 60-84, 74 | F major | 6 x 64 | jazz / 1 | swing_16th 0.25 | drums, bass, piano, lead |
| rnb | R&B | 60-100, 80 | Eb major | 8 x 100 | jazz / 1 | laid_back 0.25 | drums, bass, piano, strings, lead |
| trap | Trap | 130-160, 140 | C# minor | 7 x 96 | pop / 2 | straight 0 | drums, percussion, bass, chords, lead |

## WeightProfile (existing type) x 5 appended, names equal to the ids

## Genre fixture: tests/fixtures/mgl/genres/<id>.mgl (original; tempo in band, preset metre and key, preset engines)
