# Research: MG-1365

- Decision: "share kept local" = explicit fields found by `localBrief` / all brief fields, plus sentence characters.
  Rationale: `Brief` records explicit field names (`brief.h:109`), not character spans; inventing spans would be a new
  parser. Alternatives: character spans (new code, unverifiable mapping).
- Decision: no proxy for remote hosts unless opted in per entry. Rationale: security rule (conservative); a proxy
  variable is an allowlist bypass. Alternatives: refuse when a proxy is set (breaks corporate networks without an
  escape hatch); keep MG-1196 (fails AC-1). Owner ruling recorded.
- Decision: budget as an opt-in role-task parameter. Rationale: byte-identical default; MG-1954 already enforces the
  rule once set.
