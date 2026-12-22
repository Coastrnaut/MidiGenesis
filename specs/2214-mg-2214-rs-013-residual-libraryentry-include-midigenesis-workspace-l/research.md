# Research: MG-2214

## R1 Field placement
- Decision: an optional list on the existing entry, written only when non-empty.
- Rationale: older files, single-location entries and their bytes stay as they are; old readers ignore unknown keys.
- Alternatives: a schema bump to /2 (every file changes; rejected); a separate per-path entry list (breaks "one entry per identity").

## R2 Same path sighted twice
- Decision: one record per path, the sighting with the higher head sequence wins.
- Rationale: paths are unique locations; a re-scan may sight one twice.

## R3 Lifecycle
- Decision: rebuild sets or clears it; missing keeps last known; resolve found/moved clears it with the ambiguity.
