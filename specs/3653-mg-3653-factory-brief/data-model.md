# Data model: MG-3653

## FactoryBrief (`mg.factory.brief/1`)
| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.factory.brief/1` |
| profile | string | `funk@1` or `industrial_metal@1` |
| origin | string | `request` (built) or `imported` (FR-014) |
| number | int | ≥ 1 (0 for a single brief that is not in a pool) |
| seed | string | unsigned 64-bit decimal (a string so it survives JSON doubles) |
| title | string | 1-200 chars, no banned name |
| tempo | int | the profile's range (funk 76-130, industrial 80-180) |
| metre | string | `4/4` `3/4` `5/4` `6/8` `7/8` `12/8` |
| swing | int | 50 or 54-62; 50 for 6/8 and 12/8 |
| scale | object | {tonic: `A`..`G` plus optional `#`/`b`, mode: one of the profile's modes} |
| family | string | one of the profile's families |
| front_lanes | [string] | 2-4 distinct lane codes of the profile's dialect |
| riff_grid | string | 1-2 bars separated by ` | `; each bar has num*16/den step characters from `XxOogh-.`, with spaces between beats |
| hook | object | {lane: a pitched profile lane, notes: [{note: `A3`, steps: 1-16}] x 3-5, top: a note name}; imported: {text} (every named note in the scale) |
| form | object | {density: sparse/medium/large, sections: [{name, bars 1-32}] x 3-12}; imported: {density, text} |
| surprise | string | 1-200 chars |
| ending | string | 1-200 chars |
| derived | [string] | field names in the fill order |
| sha256 | string | 64 hex characters, over the canonical JSON without sha256 |

Fill order: metre, swing, tempo, scale, family, front_lanes, riff_grid, hook, form, title, surprise, ending.

## BriefPool (`mg.factory.pool/1`)
| Field | Type |
|-------|------|
| schema | `mg.factory.pool/1` |
| profile | string |
| seed | string |
| count | int, 1-1000, equal to the length of briefs |
| briefs | [FactoryBrief], numbered 1..count |
| sha256 | over the canonical pool without sha256 |

## Problem
| Field | Type |
|-------|------|
| number | int (0 for the pool itself) |
| code | `factory.pool_schema`, `pool_missing`, `pool_range`, `pool_duplicate`, `pool_hash` |
| detail | string, naming the field |
