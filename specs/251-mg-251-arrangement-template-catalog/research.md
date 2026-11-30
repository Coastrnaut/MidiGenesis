# Research: MG-251 Arrangement template catalog

## Before-count

8 named form templates in `src/generators/rhythm_arrangement.cpp` (`formTemplates()`): progressive_trance, pop,
edm_short, classical_aba, ambient_arc, jazz_aaba, rock, cinematic. No metre, tempo, duration, per-section roles or
aliases. MG-250 genre profiles use inline `label:bars` forms (not templates).

## Decisions

- **Separate catalog; historical templates untouched.** `rhythm_arrangement.cpp` also implements strategies (out of bounds for this agent) and its templates feed the frozen baselines; the new catalog lives in new files and the song engine falls back to it. Alternative rejected: extending the historical map.
- **Compact specification strings.** `label:bars:energy:ROLES` keeps each template on a few readable lines, is validated by a parser with typed errors, and doubles as documentation. Alternative rejected: nested initialiser lists (verbose, error-prone for 100 entries).
- **Declared duration window vs computed duration.** Each template states its intended length (e.g. radio single 3-4 min); validation computes bars x metre / tempo and must land inside the window. During design 31 of the first drafts failed this check and were corrected (structure, tempo or window) - evidence that the check is not tautological.
- **Role masks honoured by the engine.** "Roles per section" would otherwise be documentation only; the engine drops a track's notes in sections excluding its role (new templates only).
- **Distance descriptor.** Mean of (normalised section-type edit distance, capped |log2| total-beat ratio, metre mismatch, doubled mean |energy difference| over 64 normalised-time samples, capped). Threshold 0.10 means two templates must differ by at least a tenth of the maximum on average; a design-time near-pair (twelve-bar blues choruses vs minor blues choruses, 0.075) was recast as a 3/4 minor blues to separate it.

## Sources (existing register entries only; no network)

S017 (classical formal functions: sonata, rondo, minuet/trio, binary/ternary), S001 (fugue/species context), S048
(chorale phrase-cadence layout), S049 (jazz heads/choruses/solos), S020 (club groove forms), S021 (timeline/odd
metre grouping), S052 (stochastic sections), S053 (L-system growth), S054 (generative ambient), S055 (1/f-style
slow ambient arcs), S059 (gradual process), S062 (narrative tension arcs for score templates). Everything else is
labelled "general practice convention". No song, recording or song-specific structure is copied.

## Register maintenance (open item for the lead)

Suggested informs additions in `docs/research/sources.json` -> MG-251: S001, S020, S021, S048, S049, S052, S053,
S054, S055, S059, S062 (not applied here; the Markdown register has no generator in this branch).
