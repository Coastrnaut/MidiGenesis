# Converge draft (writer): MG-2704 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T014, T015: plants as patches; no product gap found by reading). Not yet built or run on this
commit: the test column names what the registered tests check; the binding converge is the one the lead names.

Entry point for every row: `studio album duplicates --project P [--album TOKEN] --controls --json`
(midigenesis_ws -> src/cli/studio/studio_album_duplicates.cpp:28 cmdAlbumDuplicates -> :60 albumDuplicates ->
:69-72 albumDuplicateControls / albumDuplicateControlsJson in src/analysis/album/album_duplicate_controls.cpp).
Input: a project with an album whose tracks hold songs. Visible result: the JSON envelope's `controls` object.
Stored: nothing (read-only command, sideEffect read; head token and order unchanged, checked by cli.album_dup_controls).

| Item | Code | Test (ctest name, labels: default product tier) |
|---|---|---|
| FR-001 default output unchanged | studio_album_duplicates.cpp:69 (controls only when the flag is set) | cli.album_dup_controls (default run has no controls, equals a rerun) |
| FR-002 controls object, schema, statement, outcome unchanged | album_duplicate_controls.cpp albumDuplicateControlsJson; cli :69-72 | cli.album_dup_controls, core.album_dup_controls (schema, statement) |
| FR-003 palette | album_duplicate_controls.cpp palette rows (overlap :115-116) | core.album_dup_controls (built pair 1/3, null overlap) |
| FR-004 baseline and margins | dupBaseline (:262 clear pairs only) | core.album_dup_controls; plant planted-2704-baseline-flagged.patch |
| FR-005 probes, miss rates | dupProbe :218, dupProbeRow | core.album_dup_controls (12 probes, rates = missed/4); plant planted-2704-probe-unchanged.patch |
| FR-006 probe_unchanged, not_applicable | dupProbeRow | core.album_dup_controls (identity probe; drums-only song) |
| FR-007 mask rows, unrelated copy | dupMaskRow :298; unrelatedCopy :126-200 | core.album_dup_controls (20/20, caught); plants planted-2704-mask-exact.patch, planted-2704-unrelated-masked.patch |
| FR-008 read-only | command sideEffect read | cli.album_dup_controls (head token and order before = after) |
| FR-009 deterministic, guard only | no new matcher; rerun | core and cli rerun byte-identical |
| FR-010 MG-746 unchanged, Qt-free | src/analysis (mg_core) | core.r6_album_dup_guard, core.r6_album_dup_mask, cli.r6_album_duplicates; governance.qt_free_core |
| SC-001 | | core.album_dup_controls (transpose, time_scale caught; mode_change rate printed) |
| SC-002 | | cli.album_dup_controls |
| SC-003 | | core.album_dup_controls with the four plants above |
| SC-004 | | core and cli reruns |
| SC-005 | | core.album_dup_controls (< 60 s) |

Plants (outside the repository): C:/GIT/MidiGenesis-tmp/spec-handover/planted-2704-{probe-unchanged,baseline-flagged,mask-exact,unrelated-masked}.patch;
each must turn core.album_dup_controls red; to be run after the build.
