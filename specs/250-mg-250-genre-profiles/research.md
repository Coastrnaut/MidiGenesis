# Research: MG-250 Genre profiles

## Before-count

Search of `src/`, `include/`, `docs/` (genre, preset, style profile): 10 genre presets in `src/generators/song.cpp`
(MG-060). No other profile registry. Analysis "style" metrics are descriptors, not profiles.

## Decisions

- **Separate catalog, historical list frozen.** Decision: new `genreProfiles()` lists historical then new; `genrePresets()` stays 10. Rationale: `baseline_tool` and the frozen round-1 benchmark iterate `genrePresets()`; growing it would change baselines. Alternative rejected: append to `genrePresets()` (breaks frozen fixtures).
- **Reuse existing engines only.** Decision: profiles combine existing strategies, grooves, grammars and scales. Rationale: MG-238..241 are adding strategies in parallel; the strategy count must not change here. Alternative rejected: profile-specific strategies.
- **Inline forms.** Decision: each new profile states its typical form as `label:bars` (existing `parseForm`). Rationale: MG-251 (template catalog) comes after; inline specs are self-documenting and need no template ids.
- **Metre carried by the profile.** Decision: `profileRequest()` sets the metre; `composeSong` already accepts any metre. Alternative rejected: changing `GenrePreset` (would alter historical struct layout used by tests and AI code).
- **Distinctness descriptor.** Decision: 12 categorical fields (spec clarification), Hamming >= 4. Rationale: categorical fields are each documented, checkable parameters; 4/12 means a third of the documented design differs. Alternative rejected: hash differences (do not establish semantic difference).

## Sources (existing register entries only; no network in this session)

| Register id | Used for | Limitation |
|---|---|---|
| S017 (Caplin, Classical Form) | classical family forms (sentence/period, ternary, minuet-trio proportions) | Haydn/Mozart/Beethoven scope; other styles extrapolated |
| S001 (Fux/Mann, Study of Counterpoint) | renaissance polyphony / species-based profiles | pedagogy, not a style corpus |
| S048 (Ebcioglu, chorale harmoniser) | chorale profile (four-part homophony, phrase cadences) | concerns a rule system, not a style survey |
| S049 (Biles, GenJam) | jazz tune-form vocabulary (heads, choruses, solos over changes) | system paper, scope only |
| S020 (Witek et al., syncopation and groove) | groove family amounts (moderate syncopation) | funk drum breaks only; preference result not a style definition |
| S021 (Toussaint, Euclidean rhythms) | timeline-based feels (son clave, tresillo) | rhythm geometry, not genre definition |
| S052 (Xenakis, Formalized Music) | stochastic/sieve experimental profile | scope only |
| S054 (CA in generative electronic music) | automaton-driven experimental profile | historical survey |
| S058, S059 (phase/process music) | minimalist process profile | scope only |

Every other parameter (tempo ranges, instrument roles, harmonic rhythm) is labelled **general practice convention**
in the profile's source note: a widely taught starting point, not a sourced fact, not a definition of the genre.
No artist, composer, band, work or recording is named or modelled.

## Register maintenance (open item for the lead)

`docs/research/sources.json` informs lists are not extended here: `docs/research/source-register.md` has no
generator in this branch and must not be hand-edited, and the drift check would not detect an informs change
anyway. Suggested additions for the lead: S001, S021, S048, S049, S052, S054, S058, S059 -> MG-250.
