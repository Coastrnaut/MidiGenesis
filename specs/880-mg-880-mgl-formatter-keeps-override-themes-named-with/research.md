# Research (MG-880)

- Decision: print the keyword bare. Rationale: the parser name rule (`isNameToken`) accepts Identifier and Keyword
  tokens after `THEME`, and items in an override block are separated by `;`, so the bare word is unambiguous; the
  track-level THEME already prints keywords. Alternatives: quoted names (grammar change, version bump, rejected as
  unnecessary); escaping prefix (same).
- Decision: test over `keywords()` from the lexer. Rationale: the parser and formatter must agree for every keyword,
  and a copy of the list would go stale.
