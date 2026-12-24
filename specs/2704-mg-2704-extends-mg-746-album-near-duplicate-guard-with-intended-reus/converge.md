# Outside converge: MG-2704 (album near-duplicate guard controls, extends MG-746)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: converged · Gaps: 0

Entry point (CLI): `studio album duplicates --controls`, registered by addAlbumDuplicatesCommand
src/cli/studio/studio_album_duplicates.cpp:98 (flag :103, param schema :81, output schema :86) -> cmdAlbumDuplicates :29
-> MG-746 guard :60 -> `if (params["controls"])` :69 -> analysis::albumDuplicateControls :70
(src/analysis/album/album_duplicate_controls.cpp:320) -> albumDuplicateControlsJson :72 (cpp:383). Call chain = "chain".
K = src/analysis/album/album_duplicate_controls.cpp.

Tests: CC = core.album_dup_controls (tests/r6/autonomy/album_duplicates/album_dup_controls_check.cpp; tier_gate; Passed);
CL = cli.album_dup_controls (album_dup_controls.cmake, real midigenesis_ws; tier_gate; Passed); MG-746: core.r6_album_dup_guard,
core.r6_album_dup_mask, cli.r6_album_duplicates (tier_gate; Passed).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 --controls; default byte-identical | studio_album_duplicates.cpp:69 (key only when set) | CL (no `controls`, two default runs equal); cli.r6_album_duplicates | MG-746 output; checked by CL | none |
| FR-002 controls object, statement, outcome unchanged | chain; K:383, statement K:27, :484 | CL (schema, statement present, outcome unchanged) | statement "Controls are advice about this guard on this album ..."; CL checks presence, not wording | none |
| FR-003 palette | chain; K:96, :330 | CC (hand-checked small album) | JSON fields | none |
| FR-004 baseline + margins | chain; K:258, :333, :412-431 | CC (planted flagged pair in baseline fails) | JSON fields | none |
| FR-005 probes transpose / time_scale / mode_change | chain; K:218-237, :302 | CC (transpose, time_scale 100% caught, mode_change rate printed); CL (3 kinds) | JSON fields | none |
| FR-006 probe_unchanged, not_applicable | K:308, :342 | CC (identity probe, drums-only song) | outcome strings; checked by CC | none |
| FR-007 mask rows + unrelated copy | chain; K:280, K:126 (not_applicable K:133, :200) | CC (extra masked note -> mask_exact false; masked-away copy -> missed) | JSON fields | none |
| FR-008 read-only | chain (reads revision only) | CL (album head token and order equal before/after, cmake:78-131) | none | none |
| FR-009 MG-746 library only, deterministic | K uses analysis::albumDuplicates | CC, CL (rerun byte-identical) | none | none |
| FR-010 MG-746 unchanged, Qt-free | core part in mg_core | core.r6_album_dup_guard, core.r6_album_dup_mask; governance.qt_free_core (Passed) | none | none |
| SC-001 fixture probes caught | chain | CC | miss rate printed in the test log | none |
| SC-002 default byte-identical | :69 | CL | none | none |
| SC-003 planted faults rejected | n/a | CC | none | none |
| SC-004 rerun byte-identical | chain | CL; CC | none | none |
| SC-005 under 60 s | chain | CC (timer, check.cpp:101-106) | none | none |

No gaps. Not on MCP or in the studio window (spec names only the CLI command). tasks.md unchanged.
