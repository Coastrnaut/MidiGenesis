# chore/fast-file-enumeration: governance/docs/policy check timings

Change: `scripts/repo_files.py` lists repository files with `git ls-files` (tracked plus untracked files that are not
ignored) when the root is a git work tree top level, and otherwise walks the root with `.git`, top-level
`build`/`out`/`.claude` and tool caches pruned (self-test temp roots are not git work trees, so they take the walk).
Converted root-level walks: `arch_check.py` (link edges), `threat_check.py` (registered tests, two walks),
`guide_facts_check.py` (registered tests), `round3_guides_check.py` (tests/src CMakeLists), `quality_gate.py`
(walk fallback now prunes). `tests/cmake/repo_hygiene_test.cmake` lists files with `git ls-files` instead of a
root-level `file(GLOB_RECURSE)` (GLOB fallback kept) and prefilters the secret scan with `git grep -l -a -F sk-ant-`
(full scan kept for `TRACKED_FILES_LIST`). Not enumeration but in the named long poles: `arch_check.py` memoizes the
comment/string stripping per file (the rules scan 1225 unique files 8134 times); `quality_gate.py` skips the
per-line loop of a file without a whole-text match (a per-line match implies a whole-text match);
`tests/scripts/test_baseline_check.py` copies only the ledger, the digest and the evidence files MG-001..MG-136 cite
instead of all of `.autonomy` (~120 MB) per case. Remaining subdirectory walks (`src/`, `docs/...`, package dirs)
cannot reach build trees or worktrees and were left unchanged.

## 1. Direct runs against the main checkout (C:\GIT\MidiGenesis, contains .claude/worktrees/slot-1..8 with build trees)

Original scripts from 6ddeb8b0 vs converted scripts, same `--root`, sequential, host shared with other agents.
Standard output and exit codes were identical for every pair (diffed).

| Check | Before (s) | After (s) | Output |
|---|---:|---:|---|
| arch_check.py (governance.architecture) | 61.3 (86.1 in an earlier run) | 5.8 | identical |
| threat_check.py (governance.threat_model) | 101.0 (104.5) | 3.8 | identical |
| guide_facts_check.py --guide ai-composer (docs.guide_*) | 47.0 (45.5) | 1.3 | identical |
| quality_gate.py check (governance.quality_gate) | 20.5 (23.6) | 17.4 | identical |
| round3_guides_check.py --feature MG-572 (static part) | 0.2 | 1.1 | identical |
| repo_hygiene_test.cmake (policy.repo_hygiene) | 66.3 | 6.7 | clean both; 2235 vs 2102 files (dropped: gitignored `__pycache__/*.pyc` only, checked in the slot) |

In the slot (no worktrees below its root, build/ only): arch 28.4 -> 24.8 s before memoization, 6.5 s after;
threat 11.6 -> 5.2 s; guide 4.9 -> 1.2 s; quality_gate 26.5 -> 17.1 s; repo_hygiene 64.9 -> 28.0 s; baseline
self-test 13.3 s standalone after.

## 2. ctest --preset windows-msvc-release -R "^(governance|docs|policy)\." -j 8 --timeout 900 (slot-3, below-normal priority)

Before: 6ddeb8b0 (122 tests, 100% passed, wall 1561 s). After: this branch (122 tests, 120 passed, 2 timeouts described below, wall 1572 s; the wall time is bounded by the untouched ledger_extend negatives, ~600 s each, not by the converted checks).
The host was heavily loaded by other agents' builds and gates during both runs, so per-test times of untouched
tests vary by up to 2x either way (for example round2_audit 396 -> 554 s, round4_migration_negative 217 -> 436 s);
compare the converted tests. The two ledger_extend negatives hit their own 600 s TIMEOUT property in the after run
(557/591 s before, untouched by this change: ledger CPU work); rerun alone they passed (round5 one in 445 s).

| Test | Before (s) | After (s) | Status after |
|---|---:|---:|---|
| governance.ledger_extend_round5_negative | 590.6 | 601.1 | ***Timeout |
| governance.ledger_extend_negative | 557.6 | 601.0 | ***Timeout |
| governance.baseline_negative | 453.6 | 104.5 | Passed |
| governance.quality_gate | 422.0 | 66.5 | Passed |
| policy.repo_hygiene | 420.3 | 35.7 | Passed |
| governance.round2_audit | 396.4 | 554.0 | Passed |
| governance.round5_migration_negative | 274.2 | 82.8 | Passed |
| governance.final_reconcile_round4_negative | 248.8 | 138.2 | Passed |
| governance.round4_migration_negative | 217.1 | 436.2 | Passed |
| governance.final_reconcile_round5_negative | 189.8 | 170.7 | Passed |
| governance.final_reconcile_round3_negative | 151.8 | 210.1 | Passed |
| governance.quality_gate_negative | 146.1 | 142.7 | Passed |
| governance.final_reconcile_negative | 103.5 | 112.5 | Passed |
| governance.distribution | 37.0 | 73.2 | Passed |
| governance.architecture | 36.7 | 20.5 | Passed |
| governance.sbom | 36.5 | 81.5 | Passed |
| governance.round3_migration_negative | 34.2 | 56.9 | Passed |
| docs.check | 31.9 | 26.0 | Passed |
| governance.release_readiness_negative | 30.6 | 21.7 | Passed |
| governance.handoff_negative | 28.4 | 17.8 | Passed |
| governance.round5_migration | 23.2 | 17.3 | Passed |
| docs.check_negative | 21.5 | 9.0 | Passed |
| governance.threat_model_negative | 20.8 | 26.8 | Passed |
| governance.provider_privacy_negative | 20.2 | 10.5 | Passed |
| governance.research_backlog_negative | 19.8 | 4.8 | Passed |
| governance.round4_migration | 19.8 | 24.5 | Passed |
| docs.round3_guides_negative | 18.9 | 21.9 | Passed |
| governance.protocol_negative | 18.7 | 16.0 | Passed |
| docs.guide_facts_negative | 17.0 | 2.1 | Passed |
| governance.threat_model | 16.9 | 8.7 | Passed |
| docs.round4_research_negative | 15.9 | 7.7 | Passed |
| governance.ledger_validator | 15.1 | 20.3 | Passed |
| governance.evidence_map_negative | 14.7 | 7.4 | Passed |
| governance.owner_scripts | 14.0 | 9.7 | Passed |
| governance.research_register | 13.7 | 22.8 | Passed |
| docs.guide_developer_architecture | 13.5 | 1.9 | Passed |
| governance.round3_migration | 13.3 | 50.1 | Passed |
| governance.active_scope_negative | 12.7 | 4.7 | Passed |
| docs.guide_privacy_security | 12.6 | 1.2 | Passed |
| governance.qt_forward_decl | 12.1 | 10.0 | Passed |
| docs.guide_ai_composer | 11.9 | 2.5 | Passed |
| governance.ci_evidence | 11.7 | 4.1 | Passed |
| governance.evaluation_protocol_negative | 10.4 | 10.7 | Passed |
| governance.gate_evidence_negative | 10.3 | 6.8 | Passed |
| governance.offline_probe_negative | 10.1 | 5.6 | Passed |
| governance.qt_attribution | 9.6 | 11.9 | Passed |
| governance.screenshot_inventory_selftest | 9.1 | 7.4 | Passed |
| governance.architecture_negative | 9.1 | 34.3 | Passed |
| governance.active_scope | 8.6 | 2.4 | Passed |
| governance.lab_bin_drop | 7.4 | 31.4 | Passed |
| governance.release_docs_negative | 6.6 | 5.9 | Passed |
| governance.workspace_fault_oracle | 5.3 | 5.3 | Passed |
| governance.handoff | 5.0 | 1.1 | Passed |
| docs.round5_research_negative | 5.0 | 1.9 | Passed |
| governance.accessibility_claims | 4.5 | 4.5 | Passed |
| docs.mgl_grammar_complete_negative | 4.5 | 5.2 | Passed |
| docs.round5_handoff | 4.3 | 1.6 | Passed |
| governance.final_reconcile | 4.1 | 9.8 | Passed |
| governance.owner_walkthrough | 3.5 | 0.9 | Passed |
| docs.song_album_guide_negative | 2.6 | 6.7 | Passed |
| docs.mgl_grammar_complete | 2.6 | 2.9 | Passed |
| governance.edit_paths_negative | 2.5 | 5.3 | Passed |
| docs.song_album_guide_mg640 | 2.4 | 5.0 | Passed |
| governance.offline_probe_selftest | 2.3 | 3.1 | Passed |
| governance.accessibility_claims_negative | 2.3 | 2.2 | Passed |
| governance.evidence_map | 2.1 | 1.7 | Passed |
| governance.research_backlog | 2.1 | 3.8 | Passed |
| governance.ia_catalogue_negative | 2.1 | 7.8 | Passed |
| governance.workspace_envelope_oracle | 1.9 | 1.6 | Passed |
| policy.secret_scan_negative | 1.8 | 1.9 | Passed |
| governance.ia_catalogue | 1.5 | 2.0 | Passed |
| docs.round5_handoff_negative | 1.5 | 8.1 | Passed |
| docs.panel_reference_negative | 1.5 | 3.2 | Passed |
| governance.round4_accessibility_gate_negative | 1.4 | 2.0 | Passed |
| governance.release_docs | 1.4 | 2.2 | Passed |
| governance.screenshot_inventory | 1.4 | 2.1 | Passed |
| governance.workspace_sqlite_oracle | 1.3 | 1.6 | Passed |
| governance.protocol | 1.2 | 2.2 | Passed |
| governance.workspace_access | 1.2 | 1.4 | Passed |
| docs.round3_guide_mg572 | 1.2 | 1.9 | Passed |
| governance.workspace_schema_oracle | 1.1 | 1.7 | Passed |
| governance.baseline_integrity | 1.1 | 3.3 | Passed |
| docs.round3_guide_mg573 | 1.1 | 3.6 | Passed |
| governance.release_readiness | 1.1 | 2.2 | Passed |
| docs.artwork | 1.1 | 1.8 | Passed |
| docs.round4_guide_mg604 | 1.0 | 2.6 | Passed |
| docs.round3_guide_mg574 | 1.0 | 4.7 | Passed |
| governance.owner_review | 0.9 | 1.3 | Passed |
| governance.owner_walkthrough_negative | 0.9 | 1.4 | Passed |
| governance.gate_evidence | 0.8 | 2.2 | Passed |
| governance.accessibility_review_negative | 0.8 | 1.5 | Passed |
| governance.round4_accessibility_gate | 0.7 | 0.9 | Passed |
| governance.keyboard_journey | 0.7 | 1.4 | Passed |
| governance.keyboard_journey_negative | 0.7 | 1.2 | Passed |
| docs.round4_scripted_journeys | 0.6 | 1.4 | Passed |
| policy.qt_abi | 0.6 | 0.2 | Passed |
| governance.accessibility_review | 0.6 | 0.5 | Passed |
| governance.daw_reaper_reports | 0.6 | 1.2 | Passed |
| governance.workspace_adr | 0.5 | 1.1 | Passed |
| governance.daw_ableton_reports | 0.5 | 1.3 | Passed |
| docs.round5_journey_oracles_negative | 0.4 | 1.3 | Passed |
| governance.workspace_access_negative_sql | 0.4 | 1.1 | Passed |
| docs.round5_journey_oracles | 0.4 | 1.1 | Passed |
| governance.workspace_adr_negative | 0.4 | 1.9 | Passed |
| governance.provider_privacy | 0.4 | 1.6 | Passed |
| governance.evaluation_protocol | 0.3 | 1.0 | Passed |
| governance.edit_paths | 0.3 | 1.0 | Passed |
| governance.baseline_report | 0.3 | 1.4 | Passed |
| docs.prompt_kit_ab_negative | 0.3 | 0.5 | Passed |
| docs.round4_scripted_journeys_negative | 0.3 | 1.3 | Passed |
| docs.round5_research_mg613 | 0.2 | 0.8 | Passed |
| docs.songwriter_guide_ab_mg628 | 0.2 | 0.4 | Passed |
| docs.panel_reference | 0.2 | 1.3 | Passed |
| governance.qt_forward_decl_negative | 0.2 | 1.2 | Passed |
| docs.prompt_kit_ab_mg625 | 0.2 | 0.8 | Passed |
| governance.workspace_access_negative | 0.2 | 1.1 | Passed |
| docs.round4_research_mg583 | 0.2 | 2.4 | Passed |
| docs.online_offer_policy | 0.2 | 1.0 | Passed |
| docs.songwriter_guide_ab_negative | 0.2 | 0.9 | Passed |
| governance.owner_scripts_selftest | 0.2 | 2.1 | Passed |
| docs.audit_fields | 0.2 | 0.8 | Passed |
| docs.audit_fields_selftest | 0.2 | 0.4 | Passed |

Sum of per-test times: before 4943 s, after 4113 s
after failures: ['governance.ledger_extend_round5_negative', 'governance.ledger_extend_negative']
