# Research: MG-3074

## R1 Where roles, templates and cadences come from

- Decision: read `LeadPlan::sections` (type, narrativeRole, bars, harmony, cadence) and the plan document's
  `HarmonyStmt` (bars and cadences) and compare with a table in the test.
- Rationale: lead_composer.cpp `narrativeRoleOf` maps type to role, the climax section is set to climax, and
  `harmonyTemplate(role, minor, bars >= 8)` gives chords and cadence; step 13 writes one harmony per distinct name
  (`<ROLE><count>`) with one cadence goal at its end in major and minor keys and absolute chords without cadence in
  modal keys.
- Alternatives: comparing against the code's own function (rejected: not independent).

## R2 Reaching both template lengths

- Decision: plan an explicit 8-type form at 120 s and at 600 s; collect (role, length) pairs; require statement at
  both lengths.
- Rationale: section bars follow the duration; a long plan gives sections of 8+ bars.

## R3 Ensemble oracle

- Decision: expected = profile roles (from `gen::genreProfiles()` by id) minus exclusions, then minus tracks named in
  "track X omitted" notes; names compared by role through the plan's tracks.
- Rationale: step 15 drops tracks whose minimum energy is never reached and notes each.

## R4 Planted faults

- Decision: (a) change the release template's cadence to authentic, (b) skip the exclusion filter; both local and
  reverted.
