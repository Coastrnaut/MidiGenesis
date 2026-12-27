# Contract: `local_summary` in `studio screen --mode combined` (and ScreenMode::Combined)

- Present only in the combined mode; every other key of the report unchanged.
- Fields: data-model.md (source, global, status, maximum_run with notes_changed in it, places, total_equal_notes, places_listed,
  places_dropped, statement).
- Status rule: global hit = value >= threshold; local = places > 0. local && !global -> local_under_global;
  local && global -> global_and_local; !local && global -> global_only; neither -> no_local_match.
- Statement: one line per status, exactly as in spec FR-004 (local_under_global, global_and_local, global_only,
  no_local_match), for example "local match under the global threshold: longest 8 notes (8 beats) in 8 places, 64
  notes in all".
- `maximum_run` also gives `notes_changed`; when it is not 0, "longest N notes" reads "longest N equal notes with C changed
  between them".
