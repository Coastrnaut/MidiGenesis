# Research: MG-1030

## R1 Reuse of MG-1029

- Decision: reuse MG-1029's object-unit pattern, comparison method, move-map/blocker/consumer formats and both checks;
  extend only the stale-path check's subsystem list. No second copy of either check.
- Rationale: one method for F09; the predecessor contracts are fixed.

## R2 Consumers and blockers (planning scan, 2026-12-09, re-run at implement)

- Literal references found in tests/tools/cmake/scripts (each updated with its move): `tests/r6/seams/
  seam_contract_frozen.cmake` held-out guard allow list (`src/cli/main.cpp`, `studio_theory.cpp`,
  `studio_analyze_seams.cpp`, `studio_album_export.cpp`; the guard's strength is unchanged because only the path
  string changes; the hashed code map in `seam-metrics.frozen.json` names analysis files only, not these),
  `tests/r6/boundary_melody|boundary_transitions/heldout_check.cmake` (`mgl_cli.cpp` stays; `studio_reproduce.cpp`
  moves), `tests/governance/r7/corpus_single_reader_test.cmake` and
  `tests/r6/mgl/taxonomy/mine_diagnostics_redaction_check.cpp` (`studio_corpus.cpp`), `tests/cli/CMakeLists.txt` and
  `tests/cli/studio/validity/r6_validity_outcomes.cmake` (`studio_validity.cpp`),
  `tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake`, `tests/r6/autonomy/log/never_promotes_check.cpp`
  and `tests/r6/autonomy/cli/dependency_direction_check.cpp` (autonomy_*), Python entry tests under `tests/r6/e*/`
  (studio_catalog, studio_core, studio_auto), `tests/unit/test_mcp_inspection.cpp` (`tool_support.h`), comments in
  `tools/evidence/entries/{e31,e34,e35,e36,e42,e43,e44,m8common.h}` (comment-only, no object change),
  `tests/r6/critique/counterfactual/README.md`.
- Globs: `seam_contract_frozen.cmake` and the held-out checks already use GLOB_RECURSE over `src/generators` and
  `src/cli`, so files in subfolders stay scanned (confirmed lines 320-337 and heldout_check.cmake:52).
- Blockers: `src/generators/catalog.cpp` (product text in `src/evolution/lab.cpp`; catalog_tool test),
  `catalog_integration.cpp`, `melody_search.cpp`, `transition_generation.cpp` (held-out checks name them; they also
  do not form a cluster), `song.cpp`, `rhythm_arrangement.cpp` (S13b, another group), `critique_check*.cpp`
  (`scripts/experiments/critique_templates.json`, experiment pipeline input during the paid window; the whole critique
  family therefore stays flat), `src/mcp/resources.cpp` (stays at the root, read by `model_ref_single_source`),
  `src/mcp/main.cpp` (`midigenesis_mcp` source named in `src/CMakeLists.txt`), legacy CLI files (FR-004).
- Planted paths in repo_check self-tests (`src/generators/y.cpp`, `src/orchestration/bad.cpp`,
  `src/orchestration/resume.cpp`, `src/mcp/m.cpp`, `src/mcp/tool.cpp`, `src/mcp/CMakeLists.txt`) go on the
  allow list.
- Rationale: FR-005/FR-007; conservative where a file feeds the paid evidence window.

## R3 Source lists and member order

- Decision: mg_mcp and the two new units list their folders explicitly and sort by file name (not full path), so the
  archive member order equals the old flat order; `src/mcp/studio` stays out of mg_mcp. mg_studio_cli keeps its sort;
  the relative order of cli and mcp/studio sources is unchanged because both prefixes sort the same way after the
  move (checked by the member-list comparison).

## R4 Walkthrough design

- Decision: the prompt asks the reviewer to find, from the repository only, how a scoped regeneration request that
  touches a locked track is validated, refused at the lock check, and, on the success path, turned into a candidate
  and committed; to name file and function for each stage, the error returned, and anything that was hard to find
  (hidden state, indirection, misleading names). Entry hint given: the user-visible commands only (studio/MCP
  regeneration), no file names. Notes kept verbatim.
- Rationale: AC05 negative path ("hidden state or over-abstracted code found is fixed or recorded").
- Alternatives: the author writes the walkthrough (rejected: AC05 requires a non-author).

## R5 Fix scope after the walkthrough

- Decision: comments and documentation only in this feature (program bytes unchanged); other findings recorded with
  owner (MG-1059 for edit.cpp behaviour; other Round 8 features by area; otherwise a backlog note).

## R6 Shared files

- Decision: S13 `edit.cpp` stays at `src/generators/edit.cpp` unchanged (single file, no cluster); S14
  `variant_jobs.cpp` moves to `src/orchestration/variants/` with `variant_ranking.cpp`; S20 `src/cli/main.cpp` stays.
  The lead is told the final paths so MG-1059..1061 and the S14/S20 successors use them.
