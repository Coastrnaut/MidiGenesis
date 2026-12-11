# Static answers to the two lead questions on the sealed overlap files (code at origin/main baeca9c69, no builds)

## Q1. mg642-real-run.md:27-35 and 62-69: can a musician see which stage changed the notes?

Partly: per stage the run records whether a change was applied, but there is no per-stage note diff.

- The production run writes each stage's checked output (stages/*.json and stages.json, tests/tools/real_validation.cpp:5763-5773).
  S6 records whether the critic's MGL diff applied: `revised.usable` false with a reason ("the critic diff was not usable",
  "has no changes", the apply error, or the plan-check refusal), else `usable` true with the revised MGL and the change
  count (tests/tools/real_validation.cpp:5105-5137). The ranking is stored next to it (:5136-5140).
- The summary names the song's source: `campaign` (S8 export) or `offline_finish` with an announcement that the song was
  finished "without critique, revision or selection" (tests/tools/real_validation.cpp:5775-5795). So a song that kept no
  refinement is labelled, but only as a JSON field in the run folder of a test tool (real_validation lives in tests/tools).
- What is missing: the run exports only the final song (song/song.mgl, .mgproj, .mid); there is no .mid per stage and no
  note-level diff between the S1 plan, the S2 alternative and the S6 revision. A musician can compare two MIDI files by
  hand with `studio smf diff --what notes` (src/cli/studio/studio_music_inputs.cpp:122-150, schema mg.smf.diff/1), but
  only after compiling each stage's MGL separately. In the studio itself, workspace revisions carry an author
  (src/cli/studio/studio_branch.cpp:292), history search can filter by author (:324-372) and `studio branch diff`
  compares versions (:508); the production runner's stages were not traced into workspace revisions here (not claimed).

## Q2. midi-for-ableton-plan.md:33-37: does any comparison identify a DAW edit after delivery?

No comparison links a DAW edit back to the delivered song.

- `--keep-copy` and its verify pass recompute the sha256 of the copied .mid and .mgl against index.csv and check every
  column against out/ (tests/tools/real_validation.cpp:75-77, 1175-1349). This proves the delivered files are unchanged;
  an edit made in the DAW lives in the DAW project or in a new export, so the index keeps verifying.
- `studio smf diff --what notes|events|maps` (src/cli/studio/studio_music_inputs.cpp:122-150) would identify the edit if
  someone passes the delivered .mid and the DAW's re-export as --a and --b; nothing runs it automatically or records the
  re-export's hash beside the index row.
- The DAW report comparers (tools/repo_check/checks/daw_reports.cpp:1-30; REAPER notes_exact/controls_exact for schema 2
  reports, MG-1088) compare what a DAW imported with the source file. They detect import loss, and would report a
  deliberate edit only as a DIFFER without separating it from an import fault; they are an owner check run on test
  inputs, not on delivered songs.
