# Research: MG-717 graded construct planting classes

- Decision: graded known-groups levels built by construction (Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7, use
  objective features against known groups); convergent/discriminant reading (Campbell & Fiske 1959,
  doi:10.1037/h0046016); construct validity needs a stated construct and a known manipulation (Cronbach & Meehl 1955,
  doi:10.1037/h0040957). Rationale: truth from the manipulation, never from a metric. Alternative rejected: labels from
  a reference metric (circular).
- Decision: eligible units chosen so every planted unit changes the song (except pitch order fixed points, labelled
  separately). Rationale: makes the directly counted quantity equal the label. Alternative: count all bars that repeat
  in the output (rejected: pre-existing repeats would make the count exceed the label).
- Decision: six levels as fractions 0, 20, 40, 60, 80, 100 % of eligible units, round half up. Rationale: equal steps,
  level 0 untouched, level 5 = full manipulation (MG-287's degrade is the full pitch shuffle).
- Decision: one label schema (MG-675) with `class: construct`. Rationale: clarification Q3.
- Decision: manifest keeps per (song, construct) one hash over outputs plus all counts (216 entries) instead of 3,888
  output hashes. Rationale: compact committed fixture with the same freezing power (any output change changes it).
- Decision: frozen hash plus deviation entries in `frozen.json`, checked by a cmake -P governance test. Rationale:
  owner rule C++/CMake tooling; the E43 entry references the same hash.
