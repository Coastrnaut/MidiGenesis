# Research: MG-1365

- Decision: "share kept local" = explicit fields found by `localBrief` / all brief fields, plus sentence characters.
  Rationale: `Brief` records explicit field names (`brief.h:109`), not character spans; inventing spans would be a new
  parser. Alternatives: character spans (new code, unverifiable mapping).
- Decision (lead ruling 2026-12-24, research R161): the passed rule of MG-1196 and MG-4072 stays. This computer and an approved
  LAN server are reached directly; an approved remote host keeps this computer's proxy settings. The first draft proposed no
  proxy for remote hosts unless opted in per provider; that was never built and is parked for the owner.
- Decision: budget as an opt-in role-task parameter. Rationale: byte-identical default; MG-1954 already enforces the
  rule once set.
