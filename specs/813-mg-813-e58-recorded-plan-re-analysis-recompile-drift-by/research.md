# Research: E58

- Decision: realise with `studio snapshot --input PLAN --seed S --out F.mid`. Rationale: the studio path X8 used (183 of
  183 identical on the pinned build). Alternatives: `studio export` (needs a workspace).
- Decision: causes (a)/(b) by statement keywords in the plan text outside string literals; (c)/(d) not_estimable.
  Rationale: no version-1 re-encoder in the studio CLI; the loader records no engine version. Alternative: a Python SMF
  re-encoder (would be new tooling outside the product path; rejected).
- Decision: unexplained = none of (a), (b). Rationale: the only testable causes; limitation stated in DEVIATIONS.
- Decision: variance on `studio metrics` values plus the adherence pass share, per provider, population variances.
  Rationale: R6-005 and R6-007 are the named scorers; point values only. Alternative: `studio analyze seeds` (seeds
  1..N, not the 20261203 family).
- Decision: keywords from docs/mgl/grammar/mgl-1.grammar.json `keywords` (R6-166 export, clarification Q3).
