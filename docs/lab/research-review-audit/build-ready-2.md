# Build notes 2: 28 pending items that mention cleanup

Read on 2026-12-12 at main eb9109643 (its product code equals the code read at 826bc4f96) and at the branch
`integ/build-1000` dc32fb42c. Only code and records were read; nothing was built or run. The same list, one line per
item, is in `build-ready-2.tsv`.

Verdicts: **ready** (build it from the note), **on a branch** (written, not on main; do not write it again), **done**,
**blocked**, **needs a decision**. "Keep" means: must not change.

## Cleanup and tooling

### MG-3434: allocate stops writing manifests. On a branch, large; merge first
- Where: `chore/mg-ledger-batch-amend` 92b5e3dcc (slot 3). Main is unchanged: `cmdAllocate` in `tools/ledger/backlog.cpp`
  still writes the plan manifest through `extendBuildManifest`. The branch is not in `integ/build-1000`.
- Left to do: T017 (full test run) and the merge. Raise the backlog count and the list of moved ids to the last id on
  main: the item names MG-1287..3433, but main now holds ids up to MG-3458.
- Keep: the manifests of plans 4 to 6 and every recorded id, byte for byte.
- Check: a second `allocate` run changes no manifest; `mg_ledger validate` passes with ids above 3433; an old-format
  binary cannot write the new file (db4cb7b6b on main had to restore the format after that happened).
- Clashes: any branch that edits `.autonomy/ledger.json`, `ledger-append.json` or `tools/ledger/*.cpp`. Allocate no new
  ids until it is merged.

### MG-3455: stale-reference scan. On a branch
- Where: `chore/lane-d-cleanup` 33d9fc649, already in `integ/build-1000`. 15 stale references, comments and docs only.
- Left to do: merge to main. Nothing else to build.
- Clashes: the docs-move branch `feat/mg-1112-1122-docs-moves` touches the same kind of lines; scan again after it lands.

### MG-3457: delete the RP-187 commit map. On a branch; the item text is wrong
- The map was never tracked on main: `specs/rp-187-commit-repoint` FR-004 forbids committing it. So there is no file to
  delete. The branch (in `integ/build-1000`) holds the proof of absence in `evidence/search.md`.
- The only copy is outside the repository. Research no longer needs it; deleting that copy is engineering's choice.

### MG-2739: no Python or PowerShell outside the allowed places. On a branch
- Where: `feat/mg-1083-2739-python-retire`, in `integ/build-1000`: rule `[deleted-returned]` in
  `tools/repo_check/checks/no_python_tooling.cpp` with five planted cases. Compiled, not run (T004 open).
- Clashes: MG-1083 and MG-2738 edit the same check and the same branch.

### MG-2765: wording of MG-965's script-size rule. On a branch, one ledger step open
- Where: same branch, `tests/governance/r8/mg965_wording_note.cmake` (`backlog.r8_492.ac01`).
- Left to do, lead only: T002 `mg_ledger wording MG-965 --note ...` (the test fails until the note exists) and T004,
  the row in `tests/test-audit.tsv`.
- AC-2 of MG-2766 asks for the same thing as AC-1 here; one test covers both.

### MG-2766: input builders of the experiment checks. On a branch
- Where: same branch, `tests/governance/r8/input_builders.cmake` (`backlog.r8_493.ac01`); `ac02` uses MG-2765's driver.
- Left to do: T006 (run), after MG-2765's ledger note.

### MG-2769: core builds without warnings on GCC and Clang, same notes on all platforms. Being built, large
- Where: `feat/mg-3448-2769-search-warnings`. Spec, plan and tasks are written; all 13 tasks are still open.
- Files: `CMakeLists.txt`, `src/CMakeLists.txt`, `cmake/MidiGenesisCompilerFlags.cmake`, `CMakePresets.json`, the 8
  warning sites in `src/analysis/listening/listening_draw.cpp`, `src/export/package.cpp`, `src/export/production_midi.cpp`,
  `src/workspace/utc_time.cpp`, `src/generators/rhythm_grammar.cpp`, `src/orchestration/contextual_actions.cpp`, plus new
  checks under `tests/core_standalone/` and the three CI workflows.
- Keep: Windows output bytes and every golden note file. A sort change that alters notes is a defect, not a fix.
- Limit: T012 and T013 read CI builds on three platforms, so it cannot be finished inside a stretch without CI. Build
  T001 to T011 and leave those two open.

## Records and process

### MG-2764: can the equivalence report prove every old case? Needs a decision; recommend closing
- `tests/governance/portability/equivalence_report_test.cmake` checks the report's layout, log files, field counts, the
  path-map commit and the completeness rules. It cannot re-prove each comparison, and the item's two lines say exactly
  that; neither states anything to build.
- The old scripts exist only in git (`mg_evidence equiv export --old-rev`); a fresh proof would rerun 42 comparisons.
- Decision: rerun the old comparisons, or accept the recorded logs as the proof. Recommended: accept them and close.

### MG-2758: E13 and E60 checks on the regenerated corpus. Needs a decision; recommend closing
- AC-1 is an experiment run, not code: the regenerated corpus is outside the repository and the experiments have ended.
  The same rerun is already listed in `docs/lab/engineering/backlog.md` (line 102).
- AC-2 is tested: `tests/unit/test_mgl_transaction.cpp` lines 352-377 and `tests/cli/mgl_patch_flow.cmake` line 40
  refuse with `mgl.tx.stale_revision`.
- AC-3 is tested: `tests/cli/studio/song/song_flow_check.cpp` lines 488-500 (exit 10, resume refused with
  `studio.song.uncertain`, a new request only after `--abandon-uncertain`).
- Decision: rerun E13, E56 and E58 on the regenerated corpus or not. Recommended: no; close with the backlog line kept.

### MG-2869: record of the retired checks. Done
- `tools/repo_check/checks/retired_checks.cpp` (tests in `tests/repo_check/batches/r6-291.cmake`) checks 17 names by a
  pinned hash, 7 scripts, field formats, that no retired script exists and that no live file names one.
- AC-1 (listing compared with an old commit) was a one-time check and needs an old build; stored outputs are local only
  by an earlier owner decision and are hashed when present. AC-2 is MG-2738, written on `integ/build-1000`. AC-3 is empty.
- Optional, small: verdict values are not pinned, so a row changed from fail to pass goes unnoticed. Pin one sha256 of
  the table rows beside `kExpectedNamesSha256` and add a self-test case with one flipped verdict.

### MG-2908: removing a critical test without a successor is blocked. Done
- `tools/repo_check/checks/capability_catalog.cpp`, self-test cases `removal-critical-without-successor-blocked`,
  `removal-unmapped-blocked`, `successor-same-config-only` and `critical-dropped-defect`; registered as
  `governance.r8_capability_catalog_selftest` in `tests/repo_check/batches/r8-g2.cmake`.
- "Only planted lists are compared" is by design: FR-010 of MG-1007 says the command runs no test.

### MG-3154: songs index never overwrites earlier runs and names arm, unit, seed and model. Ready, small
- The C++ writer is already tested: `tests/qt/test_real_validation_connect.cpp` lines 270-300 (second run gets its own
  folder, first file still there, index row checked) and `test_real_validation_cli.cpp` (nine columns).
- Missing for the Python writer, `keep_song` in `scripts/experiments/run_experiment.py` lines 508-538: nothing asserts
  that a taken name becomes `_2`, or that old index rows survive.
- Change: extend that Qt test to compare the first song's sha256 and the first `index.csv` bytes after the second run and
  to use a non-empty model; add one planted case for `keep_song` in an existing Python experiment test.
- Edge cases: same arm, unit and seed twice with different bytes; a source file beside it with the same name (today it is
  skipped, not renamed, so the new song keeps the old source; assert or fix this); a missing model written as empty.
- Keep: the column order `file,kind,experiment,arm,unit,seed,model,sha256,command`; `songs/index.csv` is read by
  `tools/evidence/equiv_compare.cpp` and `reproduce_track.cpp`.
- Related: MG-3456 (`chore/mg-3456-song-index`) adds another index builder; no shared file. MG-1083 retires Python: do the
  Python case only if `run_experiment.py` is still there.

### MG-3212: nothing asserts the RP-181 classification. Needs a decision; recommend closing
- `docs/lab/process/stale-script-refs-rp181.md` is a dated count of 1086 lines. A test of it would break at each ordinary
  edit of those files, and many are due to move or be deleted.
- A useful live rule already exists for the retired names (`retired_checks.cpp`), and MG-3455 did the newer scan.
- Decision: guard a dated count or leave it as a record. Recommended: leave it and close.

### MG-3050: stale proposals refused when what they read has changed. Done in the library
- `include/midigenesis/workspace/stale_proposal.h` (`acceptWithContext`, `acceptIfDisjoint`), tested in
  `tests/core_standalone/workspace_proposal_context_check.cpp` and `workspace_stale_accept_check.cpp`: a drum edit apart
  from the proposal is accepted, a changed chord refused with `ws.proposal.context_stale`, a register clash with
  `ws.proposal.semantic`.
- The item repeats one acceptance text three times. Open point, belonging to MG-2169: no command or window calls these
  functions yet.

## Albums and near-duplicates

Shared files: `src/analysis/album/album_duplicates.cpp`, `src/cli/studio/studio_album_duplicates.cpp`,
`tests/r6/autonomy/album_duplicates/`, `tests/r6/autonomy/album/`. Keep for all of them: schema `mg.album.duplicates/1`,
version `mg-746/1`, the provisional thresholds, the outcome names, and the recorded E31 and E32 captures under
`tests/evidence/entries/`, which read these reports. Build order: 3008, 2825, 2848, 3062.

### MG-2825: after `studio auto album`, the duplicates report covers every pair. Ready, small (test only)
- Extend `tests/cli/studio/auto_album/auto_album_saves_album.cmake` after line 108: `result report pairs` has 6 entries
  and each pair of t1 to t4 appears once; then `studio album export` writes one file per track.
- Edge cases: pair order either way round; a pair of a track with itself; an export folder that already holds files.
- MG-2832 is already covered by line 107 (second command reads the first one's revision). MG-2938 edits the same script.

### MG-2848: same seed twice is flagged, a planned reprise is not. Ready with the default below, small (test only)
- The first half is tested in `r6_album_duplicates.cmake` (the same song twice). The code has one exemption: notes of a
  motif declared in the album bible are masked. There is no "this track is a reprise" mark, contrary to the item.
- Default: express the planned reprise as a declared motif. Add a fixture album whose two tracks share only declared
  motif notes plus different material: clear. The same album without the declaration: flagged.
- Edge cases: a reprise in another key; a motif declared but not used in one track; extra copied bars outside the motif
  must still be flagged. A whole-track reprise mark would be a new feature with its own id.

### MG-3008: the duplicates report names revisions, threshold and exemptions. Ready, small
- Already there: `threshold_status` per flag, the masked spans, the album revision. Missing: each track's song revision.
- Change: in `cmdAlbumDuplicates` add a sibling of `report`, for example `tracks: [{track, branch, revision}]`, from the
  snapshots the command has loaded; `revision` is null when a track has no branch. Add it to `duplicatesCatalog()`.
- Do not put it inside `report`. The generated CLI reference and the command and MCP parity tests read the catalogue, so
  regenerate the reference in the same commit.
- Edge cases: a branch moved between two runs changes only that track's revision; two tracks on one branch.

### MG-3062: the album check lists palette, signature, motif and order. Ready, medium (test only); text partly wrong
- `checkItems` in `src/composer/autonomous_album.cpp` makes these items, but every album in
  `tests/r6/autonomy/album/albums` declares no palette or motif, so `auto_album_loop_check.cpp` (about line 75) sees six.
- Change: add a fixture album with a bible palette and one motif; assert the `palette:`, `signature:` and `motif:` items,
  and a false motif item when coverage is within chance.
- The item asks for an "order percentile" item. The code records `sequence_percentile` (line 529) as a measurement and
  on purpose not as an item. Assert it equals the report's value; do not make it an item.
- Edge cases: a motif declared for one track only; a palette with no recurring instrument; the same result on a rerun.

### MG-2701: more near-duplicate representations. Needs a decision, large
- One item holds at least five asks: group candidates with equal fingerprints, keep the top one and drop near copies,
  flag rates on altered songs, find similar sections, report a verse copied bar for bar. Some texts are cut off.
- Files: `similarity_representations.h` and `.cpp`, `src/analysis/metric_form.cpp` (only a total for repeated blocks).
  Keep version `mg-743/1`, `simrepr-songs.json` and `diversity-mg270.json`. Overlaps MG-2401, MG-2548 and MG-2142.
- Decision: which parts to build. Recommended: only the copied-verse report (section pair and bars, medium) as its own
  item; the rest after it, one item each.

### MG-2704: more checks in the album duplicate guard. Needs a decision, large
- Again several asks: palette comparison (same as MG-2667), screening against approved references (exists for songs in
  `src/analysis/originality_screen.cpp`), changed tempo or mode, miss rate, a second independent detector.
- Changing a threshold needs the E32 calibration result (MG-792); the present ones are marked provisional.
- Decision: which parts to build. Recommended: only tests with a stretched and a mode-changed copy that record what the
  guard finds today, with thresholds untouched; drop the palette part as a duplicate and hold the rest.

### MG-3076: planted rejections for the revision specialist. Ready, small to medium (test only)
- `proposeRevisions` in `src/orchestration/specialists/revision_specialist.cpp` rejects with four reasons that
  `tests/unit/test_orch_revision.cpp` checks only on kept candidates: "notes outside the window changed", "the window is
  (almost) unchanged", "too close to an accepted variant" and "does not reduce the deviation of".
- Change: look for each reason in `rejected`. An engine that ignores the seed gives the two near-copy reasons (distance
  under `kMinRevisionDistance`, 0.1). For the deviation reason, hand in a critique whose finding has a tiny deviation.
- "Notes outside the window changed" cannot be reached through the normal engine, because `regenerate_phrase` stays in
  its window. Move `outsideUnchanged` and `jaccardDistance` to a small internal header and test them directly.
- Edge cases: distance exactly 0.1 is kept; two empty windows have distance 0; a note that starts before the window and
  rings into it counts as outside. Keep reason texts and seeds: the tests and the role census read them.
