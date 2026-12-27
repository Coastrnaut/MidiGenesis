# Converge draft (writer): MG-4139 (by reading; not built or run yet, T018 waits for the combined build)

Written by hand: each requirement with the code line that meets it and the assertion that reads it.

| Item | Code | Assertion |
|---|---|---|
| FR-001 own role, then any role, then default | src/theory/low_tuning.cpp:144-150, src/theory/voice_counterpoint_instruments.cpp:352-357, used at src/analysis/analysis.cpp:34 | mg4139_range_check_check.cpp ac01 (:71-101 cello, programs 32..39), ac02 (program 81 in three roles, program 0, 120) |
| FR-002 tuned and opened first | low_tuning.cpp:145-147 (instrumentInSong first; the opened rule before the other role) | ac03 :142-166; cli AC-3 (mg4139_range_check.cmake:99-114) |
| FR-003 ranges named when asked or on a failed range check | analysis.cpp gateRangesJson, hardGate pushes r.ranges; src/cli/main.cpp:1136-1137 | ac02 :106-131; cli AC-1 (cello listed unasked), AC-2 (lead_120 with --gate-ranges) |
| FR-004 version 2 where read | analysis.h kRangeCheckVersion, GateResult::rangeCheckVersion; src/cli/mgl_cli.cpp:669 | ac04 :172-185; cli cello_objected (`range check 2`), VERSION == 2 checks |
| FR-004 (ruling 2026-12-22) export package | src/export/package.cpp, `hardGateRangeCheckVersion` after `hardGatePassed` | mg4139_range_check_check.cpp ac05 (failing and passing package; planted: report without the field reads as 1) |
| FR-004 (ruling) MCP | evaluation_tools.cpp `range_check_version` + schema; evolution_tools.cpp three fields + three schemas | mg4139_gate_version_mcp_check.cpp gate, evolve (planted: each answer without the version refused) |
| FR-004 (ruling) suggest success | src/cli/suggest.cpp `hard_gate_range_check_version` beside `hard_gate` | cli AC-5 success (single chart; planted: no version refused); chart_bytes_mg3527 7 success recordings |
| FR-004 exceptions | passing analysis without the flag (FR-007); S5a critic fact frozen by sha256 | r6_studio_analyze_seeds goldens; s5a_reference |
| Known limit: low-tuned song, cello in bass role (as before; a later entry) | low_tuning.cpp tuning first | ac03 tunedCello protects "as before" (planted: a changed verdict objects) |
| FR-004 (ruling) suggest | src/cli/suggest.cpp:671 `Reference hard gate failed (range check N): ` | cli AC-5 (exit 5, range check 2, track 07 Metal hits, note D2 bar 6; planted: old text refused); chart_bytes_mg3527 industrial-035.suggest.txt |
| FR-005 lookup that makes notes unchanged | instrumentForTrack and instrumentInSong not edited | ac04 :180 (instrumentInSong cello bass = synth_bass), cli AC-4 (21 plans, base-hashes.tsv) |
| FR-006 reason keeps its form | analysis.cpp rangeReasons text unchanged; Program branch | ac01 :78 "cello range C2..E5 (36..76, from PROGRAM 42)" |
| FR-007 output unchanged without the flag on a pass | main.cpp:1137 condition | cli AC-2 "a passing analysis without --gate-ranges lists the ranges" refusal; legacy goldens untouched (r6_studio_analyze_seeds at the build) |
| SC-001 | as FR-001 | ac01; cli AC-1 cello fails, synth bass no gate line |
| SC-002 | as FR-003 | ac02; cli AC-2 (two flagged songs, one unflagged, cello unasked) |
| SC-003 | as FR-002 | ac03; cli AC-3 drop C (tuning, low 24), synth.mid (synth_bass low 23) |
| SC-004 | as FR-004, FR-005 | ac04; cli AC-4 |
| Ledger AC-1 [planted: today's lookup] | | ac01 :99-101 (instrumentInSong passes the cello); cli :58-62 (v1 reason text refused) |
| Ledger AC-2 | | ac02 :137 planted listing; cli :84-88 |
| Ledger AC-3 | | ac03 :149 (no tuning step objects), :166 (other role before the opened rule objects) |
| Ledger AC-4 (CHART value only under a new version) | the CHART does not read this check (research ruling); research.md R5: suggest outputs of core.chart_bytes_mg3527 stay the same | ac04 :185 version risen; chart_bytes_mg3527 at the build |

Open points:
- The MCP catalogue hashes, the tool safety census and the interface index are regenerated at the build (T023).
- Nothing is built or run. At the build, also run `gate_reasons|catalogue_ranges|opened_song|mgl_gate|r6_studio_analyze_seeds|chart_bytes_mg3527|s5a`.
- The planted "version left at 1" in ac04 reads a constant, so it is weak. The checks on `rangeCheckVersion` and the JSON
  version above it are the real guard.
- cli AC-3 expects the MIDI import to give the synth bass track the bass role (program 38). If it does not, the regex
  fails and the case is moved to the project file.

## Addendum 2026-12-23 (group-6 build agent, first look; brief rules 3b, 4, 5b)

Entry points: `midigenesis mgl gate SONG.mgl [--gate-ranges] --json` and `midigenesis analyze`/`export` hard gate
(src/cli/main.cpp:1136-1137 -> analysis.cpp:34 -> low_tuning.cpp:150 instrumentForRangeCheck); MCP `evaluate.gate`
and `evolve.*` (evaluation_tools.cpp, evolution_tools.cpp); `midigenesis suggest` (suggest.cpp:671). Input: a song
whose instrument plays in another role (cello as lead). Visible result: the range verdict naming its source and
`range check 2`. Stored: export package field hardGateRangeCheckVersion (package.cpp); nothing else.
Registered tests (no history/full label): mgl.mg4139_range_check.ac01..ac05, mcp.mg4139_gate_version.gate|evolve,
cli.mg4139_range_check. Code plant (outside the repository): planted-4139-other-role.patch (low_tuning.cpp: the program
in another role not looked up) must turn ac01/ac02 and cli.mg4139_range_check red. Open: T018, T023 (build, run,
generated lists for the joiner). Outcome unchanged: one gap of strength noted above (ac04 constant); nothing new.
