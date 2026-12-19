# Research: MG-3763

- Decision: fill from the preset's RoleSpec (engine id, instrument name) only. Rationale: these are the parts S6 names
  (instruments and patterns); the preset's groove, tempo, key and form are already plan statements. Alternative: compile
  the whole preset (rejected: would override what the plan states).
- Decision: fill on a copy of the document before validation-independent stages. Rationale: every later stage
  (arrangement, channels, ranges, lint) sees an ordinary plan, so no stage needs a GENRE special case. Alternative:
  special-case the arrangement stage (rejected: lint and channel checks would disagree with the compile).
- Decision: no opt-out keyword. Rationale: stating ENGINE/INSTRUMENT/PROGRAM is the opt-out; a grammar change touches
  format, JSON and fuzz tables. Reversible.
