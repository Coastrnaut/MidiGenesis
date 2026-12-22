# Research: MG-3055 role commitment record

## R1 Where the record lives
- Decision: a new unit `role_commitments` in mg_core orchestration, beside `role_schedule`, not a change to it.
- Rationale: MG-1259 is a gated feature; a separate unit keeps its behaviour and tests untouched (stored schedules run
  as before).
- Alternatives: adding `dependsOn` to `RoleScheduleEntry` (rejected: changes a gated contract and every caller).

## R2 What "met" means
- Decision: met when the track is written by a role with a smaller merge position (named: the last such writer) or is
  in the base song; an empty write list means every track.
- Rationale: matches the schedule's merge order and its "empty = every track" rule.
- Alternatives: any writer counts (rejected: that is planted fault 2).

## R3 Old route for stored records
- Decision: `depends_on` absent -> `std::nullopt` -> "not declared"; writing omits the key; Json dump is canonical, so a
  canonical stored record writes back byte-identical.
- Alternatives: default to an empty list (rejected: would add the field on write and change replay).

## R4 How the guard catches planted checks
- Decision: one oracle table of fixtures with expected (met, reason) per dependency and expected not-declared roles; the
  real check must match it, and each planted check (all met; any writer counts; missing field refused) must fail it.
- Rationale: the same rule judges the real and planted checks, so a pass is not vacuous.
