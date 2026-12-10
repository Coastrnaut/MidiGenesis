# Quickstart: MG-1040
1. Build through the build token. 2. `ctest -R "^(export\.smf_pack_clips|oracle\..*|cli\.midi_export)$"` through the
test token. 3. Targeted: `-R production`, Studio export tests, `^(governance|docs)\.`.

## Results (slot-8, round8/mg-1037-1041-smf)

- `export.smf_pack_clips`: passed, 9 checks (clips_basic bars 9-16 with tail, pickup, sustain edges and controller
  state; clips_timebase bars 5-6 with the tempo and meter in force at the start and the 3/4 change inside; six
  refusals with destination absent and no helper folder left; no-clip byte identity of song and stems, version 3 with
  an empty clips array), 3 planted wrong values rejected (tail not cut, fabricated pickup, wrong length).
- The production oracle (`mg_oracle_smf <pack>`) passes on the v3 pack and rejects a hand-tampered copy (wrong
  length_ticks, missing tail, a clip file swapped).
- stems.json is now version 3 (versioned change): `tests/unit/test_production_midi.cpp` and
  `tests/unit/test_smf_export_v2.cpp` expect 3.
- Decision (convergence T020, reversible): a clip file carries the program change in force at its start at local 0
  (track setup so a loop plays with its sound); it is not a note and is not reported. Other controllers are reported in
  `controller_state` only, as the Clarifications say.
- Targeted run with MG-1039 and MG-1041: see the MG-1041 quickstart (one combined run for the group).
- Combined targeted run of the group (MG-1038..1041 code at 15508e7e0, `ctest --preset agent-ninja-release -j 4 --timeout 900 -R "smf|midi|golden|regression|mgl|import|decompile|production|export|bundle|album|parity|drop_report|gate_reasons|studio|^(governance|docs|oracle|cli)\." -E journal_kill_points`, test token, below normal): 884 of 887 passed. The 3 failures are not from this group: `governance.r6_evidence_build_record` (EBR-007, known), `governance.r8_dispositions` (16 r8 governance tests of other Round 8 features missing from tests/governance/dispositions.json), `governance.r8_loc_census` (no class-table row for resources/*, 20 paths, including files this group did not touch).
