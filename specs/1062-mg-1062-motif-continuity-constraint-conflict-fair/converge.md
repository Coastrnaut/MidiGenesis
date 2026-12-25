# Converge: MG-1062 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is another agent's.
Test runs: C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (core.motif_continuity, evidence.kit_regen_arms, evidence.r8_kit_ops_parity,
core.region_context_standalone, cli.candidate.fair_ab_seed_lock all Passed). Plants (plants-results.txt): basic-arm-takes-motif,
motif-copied-not-varied and retarget-not-counted turn core.motif_continuity red; final-chord-conflict-relaxed did not apply, so it proves nothing.
Outcome: gaps listed.

Product ways in (only two set the motif): (W) the studio window, Compare dock > fair pair > "Repeats the motif of the bar before" > Make
(src/gui/fair_pair_panel.cpp:65, src/gui/compare_dock.cpp:307-322 -> src/orchestration/fair_ab.cpp:291-296 options.motif ->
src/orchestration/variants/variant_jobs.cpp:421-427 -> src/generators/edit.cpp:684-697 -> src/generators/motif_context.cpp:47);
(K) the research tool `mg_evidence kit run --plan P --run-dir D` (tools/evidence/kit/run/run.cpp:139, rows tools/evidence/kit/ops/registry.cpp:38-39
-> tools/evidence/kit/ops/regen_arms.cpp:88-111 params motif, register_low, register_high -> edit.cpp:684). No midigenesis command, no studio
command and no MCP tool sets motif or a register (generator_tools.cpp:403 and studio_part.cpp:127 set only context). The hard register is
reached only through (K). Core test file: tests/core_standalone/motif_continuity_check.cpp (registered as core.motif_continuity, tests/regen_scope.cmake:61).

| Item | (a) Way in, file:line | (b) Registered test, assertion | (c) Result |
|---|---|---|---|
| FR-001 context-only options, register 0..127, off = unchanged | K: regen_arms.cpp:95-97 -> edit.cpp:567-576 | core.motif_continuity :304, :310 (context_required), :315-320 (bad_register); off: :329 | met |
| FR-002 hook = own notes of the bar before; reasons | W, K -> motif_context.cpp:33-45, :61-63 | core.motif_continuity :149-151 (no_hook only) | gap: song_start, empty_window and no_fresh_notes not tested |
| FR-003 placement (onset, length, pitch from the anchor) | W, K -> motif_context.cpp:65-75 | core.motif_continuity :125-127 (oracle :86-109, via regenerateRegion, seeds 7, 11, 23) | met |
| FR-004 whole-motif octave shift, else conflict | K -> motif_context.cpp:89 | :166-168 (conflict, hash and text unchanged); :203-206 (shift 12, step only) | met; the shift is not checked through regenerateRegion |
| FR-005 final-beat chord conflict or retarget, counted | K -> motif_context.cpp:139, :145 | :183-184, :259-261 (refusal, hash unchanged); :192-193 (retarget counted 1); :275 (0 on the full path) | met |
| FR-006 refusal leaves the song and locks unchanged | as FR-004 | :168, :222, :261 | met |
| FR-007 report fields | edit.cpp:691-697 fill RegenReport; nothing in src/ or tools/ reads motifPlaced, motifOctaveShift, registerFolded or finalBeatRetargeted | :125-126, :151, :193, :330 (folded and left-out only as 0) | gap: not reached, no way in shows the report |
| FR-008 variant context mode, default unchanged | W -> variant_jobs.cpp:421-427 | :344 (default equals), :349-351 (only "context arm" text and "differs"), :355 | gap: no test that the variant patch matches the hook |
| FR-009 kit rows regen_basic/1, regen_context/1, four hook shapes | K: registry.cpp:38-39, regen_arms.cpp:41-60, :122-123 | evidence.kit_regen_arms (tests/evidence/CMakeLists.txt:560); regen_arms.cmake:55-64 (catalog), :89 (versions 1, 1), :125-127 (basic refuses motif) | met; the shape choice by seed is not asserted |
| FR-010 paired dev run, planted conflict, listening pair | K for the run; the pair is made by the test script (regen_arms.cmake:129-155), not by mg_evidence | evidence.kit_regen_arms :72, :81, :92-93, :111-115, :146-154 | met for the run; pair: see US3/AC3 |
| FR-011 old-runner parity approvals | K: `mg_evidence kit parity` | evidence.r8_kit_ops_parity (tests/evidence/CMakeLists.txt:437-442, kit/run.cmake:629-631; t2.log Passed); old_runner/approved.json:138-147 | met |
| FR-012 Qt-free, offline, no provider | motif_context.cpp is mg_core; regen_arms.cmake:12 | governance.qt_free_core guard of the gate | met |
| SC-001 4 of 4 placed match, 1 pitch differs | as FR-003 | :125-132 | met |
| SC-002 2 of 2 conflicts refused, 1 shift | as FR-004, FR-005 | :166-168, :259-261, :203-206 | met |
| SC-003 6 of 6 attempts; 3 failed context, 3 ok basic | K | regen_arms.cmake:72, :92-93, :111-115 | met |
| SC-004 options off equals MG-1061 | edit.cpp:684 skipped with neither set | core.region_context_standalone (regen_scope.cmake:53) passes; :329 only compares two runs of one spec | met |
| US1/AC1, US1/AC2 | as SC-001; planted altered notes :138-143 | core.motif_continuity | met at the core; window: see W below |
| US1/AC3 no hook: unavailable with the reason | as FR-002, FR-007 | :149-154 | gap: song start not tested; the reason is shown nowhere |
| US2/AC1, US2/AC2, US2/AC3 | K only | as SC-002 | met; gap: a songwriter has no way to ask for a register (only K) |
| US2/AC4 context_required | K refuses first with evidence.kit.param (regen_arms.cpp:91) | :304, :310 | met at the core |
| US3/AC1, US3/AC2 | K | as SC-003 | met |
| US3/AC3 anonymous A/B pair, key outside | not reached: only regen_arms.cmake:129-155 copies the files and writes pair-key.json | evidence.kit_regen_arms :146-154 | gap: no tool makes the pair |
| US4 | as FR-008 | as FR-008 | gap (as FR-008) |
| Edge: drums rhythm only | motif_context.cpp:54 | :295-297 | met |
| Edge: fewer fresh notes than hook notes; collision with locked notes | motif_context.cpp:65 | not tested | gap |

```
PATH   window: Compare dock > fair pair > setting "Repeats the motif of the bar before" > Make (offscreen)
INPUT  a song with notes in the bar before the chosen bars; bars 3-6, seed 7
SEES   status "A plain version was needed on the way"; origin lines A and B naming "repeats the motif of the bar before"
STORED two candidates and the plain version; the branch head is unchanged
KILL   not covered: no kill after the candidates are stored
NOT    from bar 1 the motif choice is greyed out with "There is no bar before bar 1 ..."
TEST   gap: the slot fairPairChoices (tests/gui/test_ab_audition.cpp:1042, asserts :1099-1105) is not in the gui.ab_audition list
       (tests/qt/CMakeLists.txt:1570-1574), so it is not in the gate; it also checks the text, not the hook relation
```
```
PATH   command: mg_evidence kit plan --definition regen-arms-dev.json ... then mg_evidence kit run --plan plan.json --run-dir run
INPUT  three dev briefs, master seed 1062; planted copy with register_low 60, register_high 62
SEES   exit 0; result status ok, then completed_with_failures; operation_versions regen_basic 1, regen_context 1
STORED run/attempts.jsonl (six rows), run/artifacts/*-song.mid
KILL   not covered (cli.group5_midi_export_e2e step 6 kills part-clip, not kit run)
NOT    the conflict run: every context attempt failed regen.context_conflict, every basic attempt ok
TEST   evidence.kit_regen_arms (gate tier, label evidence), runs the mg_evidence binary itself
```

Checklists: regen.md CHK005, CHK006 and one requirements.md item are still open (await a new reading after the 12-23 repairs).
