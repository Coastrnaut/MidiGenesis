# Research: MG-3018 role change report

## R1 Source of the changes
- Decision: the report takes role changes as input (role, author, accept state, NotePatch); it does not read the store.
- Rationale: proposals, partial accepts and declines are recorded by several gated features (MG-1581 proposal review,
  MG-2826 work record); a pure report keeps them unchanged and lets each caller supply its records.
- Alternatives: read the workspace event log directly (rejected: couples the report to store formats owned elsewhere).

## R2 Bar computation
- Decision: `timeMap.tickToBar(start).bar + 1` for each note start; a modified note's old start comes from the base
  note found by stable id, its new start from `modify.start` when set.
- Rationale: uses the song's meter, so meter changes count correctly (US1-4).

## R3 Patch shape
- Decision: reuse `notePatchFromJson` (the mg.role.result note patch shape) for stored changes; its refusal is passed on
  as `orch.change_report.patch`.

## R4 Oracle
- Decision: one judge over the report JSON (expected roles, per change bars, tracks, author, accept state, role union);
  planted reports (new position only, author dropped, all accepted) are made by editing the product output or by a
  bar rule variant, and judged by the same function.
