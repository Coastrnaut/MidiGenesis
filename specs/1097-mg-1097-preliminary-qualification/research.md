# Research: MG-1097

- R1 Reuse MG-1051 unchanged. Decision: bind and evaluate only through `cmake/release_candidate.cmake`. Rationale: one
  checklist, no duplicate release gate (planning note §2). Alternative: a qualification subcommand (rejected, second
  verdict).
- R2 Records outside the tree. Decision: `.autonomy/evidence/MG-1097/<sha>/`. Rationale: committing records changes
  the candidate SHA and makes the tree dirty for later binds; the evidence folder is the project's record store.
- R3 Owner task mapping. Decision: musician_tasks for all five, plus offline_first_song (AC01) and inspector_presets
  (AC04, AC05), because only those areas require `human_task` in checklist v1. Alternative: add kinds to
  scoped_safety and arrangement (rejected: changes MG-1051 data; a later checklist version may add them).
- R4 Summary. Decision: sort evaluation lines; no status logic. Mismatch check: every `area` line appears exactly once
  in the summary.
- R5 REAPER. Decision: automated SMF v3 run = engineering `product_run` (midi_daw); owner observed import =
  `host_report`. Rationale: checklist v1 makes host_report owner-only.
- R6 Starter MIDI. Decision: the installed sample list (`docs/samples/samples.json` today: ambient_piano_sketch,
  cool_jazz_sketch, folk_waltz_sketch, morning_canon) is the shipped set; the rights review is one owner
  `rights_review` record listing each file's digest, version, seed and import steps.
