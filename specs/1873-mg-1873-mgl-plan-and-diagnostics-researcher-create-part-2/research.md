# Research: MG-1873

- Decision: an `mg_evidence kit` command beside the MG-1109 scoped operations. Rationale: the scoped brief, the lock
  application and the plan path already live there; a studio verb would duplicate them in slot 3's studio area.
  Alternative: `studio mgl base-check` (rejected: shared studio file, and the studio has no scoped brief reader).
- Decision: seed 0 fixed in code (the AC's "fixed check seed"); the brief's seed is never read.
- Decision: scope notes = notes of scope tracks whose start lies in [barToTick(from_bar-1), barToTick(to_bar)).
  Locked notes = notes of lock tracks (as compileBase counts p_den). Minimums 8 and 16 from the AC.
- Decision: by-construction checks plant a pitch change (+1 semitone, or -1 at 127) on a copy and compare; vacuous when
  no note exists to plant on or when the comparison misses it.
- Codes (result list, in order): compile_failed, scope_bar_empty, scope_notes_below_minimum,
  locked_notes_below_minimum, lock_check_vacuous, scope_check_vacuous. Refusals reuse evidence.kit.base_plan_missing and
  evidence.kit.scope_invalid.
