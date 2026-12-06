# MG-760 seam observation record (research condition C4 on MG-756)

Question: did any command run in slot-4 produce seam report or seam metric output (`seam.*` ids, `analyze` with seam
metrics, metric_seam) on songs realised by the MG-760 boundary-aware arm?

Answer: **none.** No command run in slot-4 computed or printed a seam report or seam metric on boundary-aware output.

How this was checked: from the agent's own transcript of tool calls in this session. The MG-760 implementation and
every boundary-aware realisation happened after the session's last context compaction, so the transcript covers all of
them. No new command was run to find out.

Boundary-aware output was produced only by these commands (2026-12-06, UTC, approximate from log times):

- 07:05-07:35: `ctest -R "^(core\.r6_boundary_melody|governance\.r6_boundary_engine_heldout|cli\.r6_engine_mode_flag)$"`
  (several runs, including the evidence run at 07:32). `core.r6_boundary_melody` compiles in memory and compares notes.
  `cli.r6_engine_mode_flag` writes `boundary.mid` in the build tree and compares sha256 values.
- About 07:25: one manual probe, `midigenesis_studio_core studio reproduce --mgl tests/r6/boundary_melody/songs/two_sections.mgl --seed 2 --engine-mode loud --json`.
  It reported SMF and track hashes only, and with the flag still unmapped it realised the default mode.
- about 07:55-08:16 and about 08:20-08:50: two full Release `ctest --preset agent-ninja-release` runs (at 34dde3310 and
  3abac8f0f). They run the three tests above, which never call seam metrics. The seam tests (`core.r6_seam_metrics`,
  `governance.r6_seam_contract_frozen`) run only on their own default-mode fixtures and the R6-004 songs; they never
  read boundary-aware output.

The held-out guard `governance.r6_boundary_engine_heldout` checks that the engine path names no seam metric, registry
entry point, cadence classifier, key estimator or `"seam.` filter. For this arm, `seam.closing_tonic` and
`seam.closing_long_note` are true by construction (FR-011), so they are never evidence.
