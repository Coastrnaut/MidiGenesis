# Data model: MG-634

All entities are read-only program data in mg_core; nothing is persisted.

## PresetAlias (`mg::gen`)

| Field | Type | Rule |
|---|---|---|
| phrase | string | normalised (R2), non-empty, unique across the table |
| preset | string | a catalogued preset id (`gen::findGenreProfile` succeeds) |
| origin | string | `id`, `name` or `synonym` |

Table order: sorted by phrase (byte order), so listings are stable.

## PresetResolution (`mg::gen`)

| Field | Type | Rule |
|---|---|---|
| preset | string | the chosen preset (matched or fallback); always catalogued |
| matchedPhrase | string | empty iff fallback |
| wordIndex | size_t | start word of the match (0 on fallback) |
| fallback | bool | true iff no phrase matched |
| alsoMatched | vector<string> | distinct preset ids, first-appearance order, never contains `preset` |
| announcement | string | always non-empty; on fallback names the fallback preset and says no genre word matched |

## WeightProfile (`mg::analysis`, extended)

| Field | Type | Rule |
|---|---|---|
| name | string | profile / preset id |
| weights | map<string,double> | non-negative, sum 1, catalogued metric ids |
| targets | map<string,double> | optional point targets (copied with a derived basis) |
| basis | string (new, default `authored`) | `authored`, `derived:<authored profile>` or `neutral` |

`presetWeightProfiles()`: exactly one profile per `gen::genreProfiles()` entry, same order.

## ConstraintSet / FallbackReport (`mg::ai`, extended)

- `ConstraintSet::presetResolution` (`gen::PresetResolution`): the resolution of the prompt; `genre` stays unset on
  fallback (so explicit-choice lists do not claim a genre the person did not name).
- `FallbackReport::presetNote` (string): the announcement when the algorithmic planner used the prompt's resolution.
