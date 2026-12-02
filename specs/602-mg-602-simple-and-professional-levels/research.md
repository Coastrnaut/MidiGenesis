# Research: MG-602 Simple and professional levels

No new external source. Design follows MG-584 (information-architecture.md section 2.2: "the level switch shows more or
fewer contextual panels on each page; it never hides a primary task") and the Round 3 sources S381 (progressive
disclosure) and S382 (views over one set of tracks).

## D1. Catalogue facts decide the level

- Decision: Simple = primary or new-user items, Settings homes, two documented overrides.
- Rationale: one source of truth (MG-584 catalogue already records users, frequency and primary); no second
  hand-curated list to drift.
- Alternatives: frequency-based rule (every_session only) hides tracks-related sometimes items new users need; a
  hand list per panel (drifts from the catalogue).

## D2. Presenter after the MG-395 layout

- Decision: the presenter connects to the same view-state signal after the shell and only removes Professional items;
  the MG-395 layouts keep deciding the defaults.
- Rationale: avoids two layout authorities; the core check proves the Simple defaults are inside the Simple set.

## D3. Tables in code, checked against the catalogue

- Decision: generated once into src/shell/levels.cpp, compared both ways by core.shell_levels.
- Rationale: the catalogue is not shipped with the studio; the check catches drift.
