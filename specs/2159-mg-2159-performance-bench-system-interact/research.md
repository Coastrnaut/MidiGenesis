# Research: MG-2159

## R1 Where the declaration lives
- Decision: read composition metadata `mgl.style`, then `mgl.genre`, both written by the MGL compiler.
- Rationale: they are the only declared-style records a song carries; nothing new to store.
- Alternatives: parse the brief (rejected: the brief is optional and not part of the song); add a new key (rejected: duplicates the declaration).

## R2 Which profiles a declaration may select
- Decision: catalogue profiles only (genreWeightProfiles, presetWeightProfiles, extraWeightProfiles).
- Rationale: range profiles and `industrial-v2` belong to the CHART work under decision 325; a free-text declaration must not reach them.
- Alternatives: weightProfileFor as-is (rejected: `style range-funk` would select a CHART range lock).

## R3 Order against the preset
- Decision: explicit, project preset, style, genre, default.
- Rationale: a generator-recorded preset is an exact record of how the song was made; the spec keeps explicit and project unchanged (SC-002).

## R4 Matching
- Decision: exact after trimming surrounding spaces; empty means not declared.
- Rationale: profile names are exact for `--weights`; synonyms would hide mismatches.
