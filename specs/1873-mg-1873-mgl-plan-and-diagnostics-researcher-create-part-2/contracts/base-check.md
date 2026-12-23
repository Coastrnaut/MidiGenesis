# Contract: `mg_evidence kit base-check --brief FILE [--json]`

Exit 0 with `{"schema":"mg.kit.base_check/1","seed":0,"feasible":<bool>,"codes":[...]}`; feasible is true exactly
when codes is empty. Codes in order: compile_failed (alone when present), scope_bar_empty, scope_notes_below_minimum
(< 8), locked_notes_below_minimum (< 16), lock_check_vacuous, scope_check_vacuous.
Exit 7: evidence.kit.base_plan_missing (no scoped object or no base_plan), evidence.kit.scope_invalid (unknown lock or
scope track, bars out of order or beyond the song). Exit 2 usage, exit 3 unreadable file.
No note, pitch, bar content or plan text is ever printed.
