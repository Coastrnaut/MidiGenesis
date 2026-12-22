# Research: MG-1407

- Today: GrammarFuzzFinding {kind, stage, caseIndex, detail}; the offending item is in `detail` text
  ("<code> on a derived sentence: ...", "<class>: expected ...", "<variant>: [..] vs [..]", the unsanitized code).
- Decision: set `code` and `name` at each push site (the site knows the item); `code` from the kind only. Rationale: no
  parsing of free text. Alternative: parse `detail` (rejected: brittle).
- Decision: case-level faults (exception, timeout, unbounded, roundtrip) name the case's production; harness
  exception names `harness`. Rationale: the production is the construct the reader failed on and does not depend on
  the seed.
- Decision: `findingIdentities(report)` returns the sorted set of "code\tname"; the test compares two seeds.
- Studio `mgl fuzz` finding_list (src/cli/studio/studio_mgl.cpp) is another slot's file: follow-up.
