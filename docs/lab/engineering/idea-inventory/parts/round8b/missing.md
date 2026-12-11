# Round 8 planning docs, second half: missing and partly-done ideas

Part round8b of the idea inventory: files 26..50 of `docs/lab/engineering/rounds/round8/` at 58868b246 (25 files).
Full rows are in `ideas.tsv` (IDEA-1000..IDEA-1238); file coverage in `coverage.tsv`.
Counts: 112 implemented, 40 ledgered, 48 partly done, 37 missing, 2 rejected or superseded (239 ideas).
Most Round 8 work is already merged on main (gate/c-r8-2, 2eb9ba710) but its MG ids are still "pending" in the ledger.
"Implemented" below means every spec task is ticked and the code is on main, waiting for its gate record.

## 1. Python retirement is mostly not done (the biggest gap)

The C++ replacements exist, but the old Python is still tracked (292 .py files outside .specify).

- IDEA-1211 (missing): delete stats.py and its tests once the native stats oracle has parity; the oracle exists, the deletion does not.
- IDEA-1213 (missing): delete theory_reference.py; E51 still names it (tools/evidence/entries/e51.cpp:7).
- IDEA-1215 (partly done): all 42 entry drivers are C++, but run_experiment.py, studio.py, evidence.py, validity.py, corpus.py, freeze.py and 42 analysis.py are still tracked.
- IDEA-1208, IDEA-1216, IDEA-1048 (partly done): tests/r6 still holds 115 .py files; MG-1083 has 1 open task.
- IDEA-1042 (partly done): MG-965 ticks still disagree with the tree (smf.py, validity.py tracked).
- IDEA-1033 (partly done): rebind governance.r6_stats_parity to the native oracle and retire stats.py.
- IDEA-1071 (partly done): two Python workspace oracles remain in tests/scripts (MG-1131 has no tasks yet).
- IDEA-1226 (missing): CI and CTest still need Python (windows-ci.yml:122, :509; 282 tests use Python).
- IDEA-1225, IDEA-1022 (partly done): shrink the no-Python allow-list and drop PYTHONDONTWRITEBYTECODE (MG-1084 has no spec yet).
- IDEA-1102 (missing): retire the Python value emulation and step interpreter (pyfmt.cpp, run_steps.cpp); no MG id.
- IDEA-1112 (missing): one shared default-Python constant; goes away if MG-1084 lands.
- IDEA-1224 (missing): one Round 8 equivalence report per group before the last removals.

## 2. Research-owned docs/lab Python has no owner id

round8-plan.md:93 and allocation-draft.md:360 say this is research work with no MG id, and nothing has moved yet.

- IDEA-1047, IDEA-1051 (missing): retire family E research Python (Round 6 renderers, paper v1, RP one-offs, lab one-offs, network clients).
- IDEA-1217 (partly done): the citations/sources check is native (MG-1017); build_sources, integrate and reread_audit are still Python.
- IDEA-1218, IDEA-1219, IDEA-1220, IDEA-1222 (missing): the networked clients, the Round 6 proposal generator, the eng-support tools and the lab studies have no C++ home, and no retirement decision.
- IDEA-1221 (partly done): paper v1 experiments; only the X1 census input is ledgered (MG-1118).
- IDEA-1223 (missing): archive index for finished one-off studies (owner Q4 unanswered).
- IDEA-1230 (missing): label head reruns as post-Round-8 drivers; the frozen commit stays the record.

## 3. Oracle independence checks have holes

- IDEA-1029 (missing): reverse-edge check; mg_repo_check still compiles the oracle SMF source (tools/repo_check/CMakeLists.txt:46).
- IDEA-1031, IDEA-1040 (missing / partly done): copied-code (shingle) similarity check between oracle and product sources.
- IDEA-1035 (partly done): no published MT19937 vector test on both sides.
- IDEA-1207 (partly done): parity logs do not state the ULP rule or the C runtime version.
- IDEA-1034 (missing): src/analysis/metric_rhythm.cpp:147 still cites a deleted .py oracle.
- IDEA-1205 (partly done): rules R1-R7 are only partly enforced by checks.

## 4. Consent store (MG-896) review fixes are not done

The MG-896 code is on main (f971be4fb), but none of the review findings are fixed.

- IDEA-1116: a failed revoke is silent (src/qt/consent.cpp:95-105).
- IDEA-1117: race when a stale lock is removed (consent_store.cpp:166-168).
- IDEA-1118: the test store override comes before the oracles include (tests/CMakeLists.txt:262 vs :266); evidence runs have no store of their own.
- IDEA-1119: falls back to a relative path when no home folder exists (consent_store.cpp:205).
- IDEA-1120: no fsync before rename, and no documented reset.
- IDEA-1121, IDEA-1122, IDEA-1123: schema /2 forward rule, a core-preset test with a mid-replace fault, and a re-review of the E42 consent captures.

## 5. Build, test speed and test honesty

- IDEA-1016 (missing): split the single mg_core_tests runner; no MG id names it.
- IDEA-1010 (partly done): split the longest gate tests (MG-1200 0/30 tasks, MG-1198 9/15).
- IDEA-1013 (partly done): Ninja + sccache gates are opt-in only (gate.cmake:47, :59-66).
- IDEA-1004 (partly done): 23 recorded.tar.gz archives are still tracked (MG-1035).
- IDEA-1000, IDEA-1002, IDEA-1017, IDEA-1109 (partly done): test catalog, CTest rename map (MG-1165 0/12), tier presets (MG-1164 0/15) and area labels (1,599 of 2,008 tests unlabelled).
- IDEA-1006, IDEA-1021 (partly done): no pass on a retry alone; a core-only configure with Python and docs absent.
- IDEA-1236 (partly done): no acceptance id yet for the byte-equal release-folder manifest.

## 6. Reliability and release

- IDEA-1062 (partly done): reliability fault map exists, but the independent review column says "pending" (MG-1092).
- IDEA-1067 (partly done): no junction case for export (fault map F40-18 gap).
- IDEA-1068 (partly done): SMF refusals tick_overflow, meta_too_large and sysex_too_large have no tests.
- IDEA-1074 (missing): measure the fsync cost on autosave.
- IDEA-1077 (partly done): RR4 still refuses every tag, with no owner-authorization path (release_readiness.cpp:704-709).
- IDEA-1073 (partly done): beginner walkthrough by a non-author, and an SBOM/licence rerun on the candidate.
- IDEA-1057 (partly done): max_tokens stops count as failed attempts; MG-1141 and MG-1128 have no tasks yet.
- IDEA-1060 (partly done): the paid program still lives under tests/qt, not tools/real.

## 7. Experiment kit and docs-as-input

- IDEA-1024, IDEA-1103 (partly done): experiments.cpp:32-37 and op_experiment.cpp still use regex on Markdown.
- IDEA-1094 (missing): rewrite the four .claude/skills/r6-* skills as kit skills; no MG id.
- IDEA-1101 (partly done): data-only proof that a new comparison is a JSON file only (MG-1042 25/26, MG-1046 20/21).
- IDEA-1104 (missing): review rule "no second runner, DSL, daemon or scheduler" has no check.
- IDEA-1105 (missing): measure new-experiment effort and the kit's build/gate cost.
- IDEA-1023, IDEA-1025 (partly done): the entry retirements (MG-1085) have no spec yet.
- IDEA-1087, IDEA-1089 (partly done / missing): some machine data is still under docs/, and src/mcp/main.cpp:3,:127 still cite doc paths.

## 8. Documentation consolidation

- IDEA-1084, IDEA-1090 (partly done): fewer than 40 docs; 1,771 .md are tracked outside specs/; MG-1099..1126 are mostly at 0 tasks.
- IDEA-1227 (missing): docs cleanup after the ports (scripts/experiments/README.md still tracked).
- IDEA-1115 (missing): retire docs/lab/macos.md after the Mac channel ends.
- IDEA-1113, IDEA-1114 (partly done / missing): X38 run-plan addendum; confirm each Phase B build_commit and the 80 vs 415 USD cap.

## 9. Product slices still open

- IDEA-1148 (partly done): scoped regeneration, MG-1059 has 1 task open.
- IDEA-1168 (partly done): scripted DAW edit and reimport, MG-1090 8/12.
- IDEA-1179 (partly done): scoped paid request builder, MG-1109 10/24.
- IDEA-1107 (partly done): hand-table hook oracle, MG-1056 14/15.
- IDEA-1135 (partly done): hash helpers in one place, MG-1026 24/25.
- IDEA-1197 (missing): in-app versus stdio MCP parity (MG-1135 reserved, not allocated).
- IDEA-1235 (missing): "Safe Open in REAPER", deferred until the owner approves.
- Ledgered with no spec work yet (40 rows, see ideas.tsv): for example MG-1104..1107 (composite naming, unknown weights, metric-family oracle port, one melody-line rule), MG-1117..1125 (doc folds), MG-1129 (Newcombe method 10), MG-1130, MG-1132..1139.

## 10. Process

- IDEA-1111 (missing): a repeatable branch-audit method (merge-base, git cherry, blob check) before any unmerged branch is deleted.
- IDEA-1204 (partly done): the equivalence rule has no path map yet for the research tools.
