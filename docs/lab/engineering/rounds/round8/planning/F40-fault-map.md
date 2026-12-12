# R8F40-A fault map (temporary planning data, folds into the F40 spec)

Static, doc-only. Input revision `e2e2415c6` (round8/integ); registrations from the F05 census
(`census/test-census.csv`, VS/Ninja Release lists). No configure, build or test run was done for this map. "Asserts"
is taken from each test source's header comment and a reading of its cases; a reviewer must confirm each row before
it counts as evidence.

Acceptance cases (master plan §6.2): AC01 crash save, AC02 concurrency, AC03 disk full, AC04 path/symlink/Unicode,
AC05 sanitizers, AC06 platform. Two extra rows from the handle text: **MAL** (malformed MIDI/MGL/JSON input) and
**PROC** (process cleanup).

Registration notes: Qt tests are added by `mg_add_qtest` at `tests/qt/CMakeLists.txt:12`; the column gives the list
line that names the test. `R` = RUN_SERIAL. All runners and sources were resolved through the CMake file API.

## 1. Map of existing tests

### Workspace commit, crash and recovery (AC01, some AC02)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| core.workspace_atomic_standalone | tests/workspace/CMakeLists.txt:157 | tests/core_standalone/workspace_atomic_check.cpp | Memory store: approval stores version, head move, decision and proposal together; every refusal (stale token, lock violation, oversized rationale, agent approval) stores nothing; injected commit failure leaves no decision, proposal pending | AC01, AC02 |
| test_workspace_atomic | tests/qt/CMakeLists.txt:63 | tests/workspace_qt/test_workspace_atomic.cpp | Same on real SQLite with foreign keys; fault before COMMIT and after decision insert leave no decision/revision; survives reopen | AC01 |
| governance.workspace_fault_oracle | tests/qt/CMakeLists.txt:76 | tests/scripts/test_workspace_fault_oracle.py (Python) | Independent all-or-nothing oracle: fault injected at each statement of the approval commit | AC01 |
| test_workspace_crash | tests/qt/CMakeLists.txt:69 | tests/workspace_qt/test_workspace_crash.cpp | Child process stopped at exact points and killed (TerminateProcess); reopen shows receipt/candidate with the hashes the child reported, or nothing | AC01 |
| test_workspace_powerloss (R) | tests/workspace_saving.cmake:73 | tests/workspace_qt/test_workspace_powerloss.cpp | Child terminates itself before and after every statement of the third save's transaction; each ACKed version survives, no partial version | AC01 |
| test_workspace_durability | tests/qt/CMakeLists.txt:60 | tests/workspace_qt/test_workspace_durability.cpp | Effective SQLite durability modes recorded and read back; read-only opens write nothing; in-memory target refused; WAL refusal opens only as explicit recorded fallback; no path in messages | AC01 |
| core.workspace_durability_standalone | tests/workspace/CMakeLists.txt:150 | tests/core_standalone/workspace_durability_check.cpp | Save tracker is "saving" (never "saved") at commit; injected commit failure leaves tracker failed and head unchanged | AC01 |
| core.fault_autosave_uncertain_standalone | tests/fault_storage.cmake:9 | tests/core_standalone/fault_autosave_uncertain_check.cpp | Commit published but reported failed: never "saved" before confirmation; retry confirms without a second version; other writer's head still refused as stale | AC01, AC02 |
| core.workspace_recovery_standalone | tests/workspace_saving.cmake:60 | tests/core_standalone/workspace_recovery_check.cpp | Dirty/clean classification after simulated stop; scan writes nothing; recover marks dispatched attempt uncertain, keeps score/drafts/proposals, sends nothing; read-only refuses recover | AC01 |
| test_studio_recovery (R) | tests/qt/CMakeLists.txt:190 | tests/gui/test_studio_recovery.cpp | Studio reopen after simulated stop: recover shows same score/drafts/proposal; read-only open leaves file byte-identical; export of recovered state | AC01 |
| test_crash_before_dispatch (R) | tests/fault_injection.cmake:27 | tests/fault/test_crash_before_dispatch.cpp | Provider request killed at intent, dispatch mark, before transport; reopen shows exact state, nothing resent | AC01 |
| test_crash_after_dispatch (R) | tests/fault_injection.cmake:34 | tests/fault/test_crash_after_dispatch.cpp | Killed in call, after response, inside receipt transaction; request shown as uncertain, no automatic resend | AC01 |
| test_crash_after_candidate (R) | tests/fault_injection.cmake:41 | tests/fault/test_crash_after_candidate.cpp | Killed right after the candidate's durable write, before view refresh; candidate found once on reopen | AC01 |
| test_crash_during_approval (R) | tests/fault_injection.cmake:49 | tests/fault/test_crash_during_approval.cpp | Killed before/after every statement of every approval transaction; reopen shows exactly old or new whole state | AC01 |
| test_crash_during_manual_edit (R) | tests/fault_injection.cmake:56 | tests/fault/test_crash_during_manual_edit.cpp | Killed during drag, debounce and save; reopen shows last acknowledged edit; bounded transient loss announced by the badge | AC01 |
| test_fault_corruption | tests/fault_storage.cmake:31 | tests/workspace_qt/test_fault_corruption.cpp | Damaged copies (never originals) of song files get a verdict from an independent reader: detected/recovered; originals hash-unchanged | AC01 |
| core.durable_critique_standalone | tests/workspace/CMakeLists.txt:200 | tests/core_standalone/durable_critique_check.cpp | Critique loop rounds persisted; interrupted loop resumes to the same end; candidate stored before crash found once; stale and foreign bases refused | AC01, AC02 |
| core.workspace_revision_restore_standalone | tests/workspace_alternatives.cmake:55 | tests/core_standalone/workspace_revision_restore_check.cpp | Restore appends one version with equal content hash; undo returns; refusals incl. stale and read-only | AC01, AC02 |
| test_studio_restore | tests/qt/CMakeLists.txt:190 | tests/gui/test_studio_restore.cpp | Studio restore by id/name appends exact content; earlier versions loadable after reopen | AC01 |
| test_session_view_restore (R) | tests/qt/CMakeLists.txt:190 | tests/gui/test_session_view_restore.cpp | Session view state restored on reopen (UI state, not data integrity) | AC01 (weak) |

### Experiment journal and scripted commits (AC01)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| governance.r6_journal_atomic | tests/r6/experiments.cmake:325 | tests/r6/pipeline/resume/journal_atomic.cpp | Run killed inside each atomic write (after temp synced, before rename): target absent or complete earlier version; resume removes temp, never reads it | AC01 |
| governance.r6_journal_kill_points, _2, _3 (R), _4 | tests/r6/experiments.cmake:335 | tests/r6/pipeline/resume/journal_kill_points.cpp | 60 kill points (each kind plus seeded draws), whole process tree killed, resume reaches the reference content root; 4 shards | AC01, PROC |
| cli.r6_studio_script_kill_census | tests/cli/CMakeLists.txt:725 | tests/cli/studio/script/kill_census.cpp | `studio run --atomic` killed after each line and at seeded commit statements on real SQLite: all or nothing | AC01 |
| core.r6_studio_script_atomic | tests/core/CMakeLists.txt:785 | tests/cli/studio/script/studio_script_core_check.cpp | Failing line commits nothing; per-line mode keeps earlier versions; moved target refused as stale | AC01, AC02 |

### Concurrency (AC02)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| test_fault_edit_race (R) | tests/fault_storage.cmake:41 | tests/workspace_qt/test_fault_edit_race.cpp | Person and assistant act at once through the single writer queue; stale approval refused, candidate rebased and re-validated; no lost edit | AC02 |
| test_workspace_lock (R) | tests/qt/CMakeLists.txt:125 | tests/workspace_qt/test_workspace_lock.cpp | Two real processes: second opener read-only, edits refused, takeover only after release; killed holder never keeps the lock | AC02, PROC |
| test_fault_consent_race (R) | tests/qt/CMakeLists.txt:38 | tests/qt/test_fault_consent_race.cpp | Consent/privacy interleavings against a loopback server: no request reaches the server without consent (provider race, F39 scope) | AC02 (provider) |

### Disk full, write failure, backup and restore (AC03)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| core.workspace_disk_fault_standalone | tests/workspace_saving.cmake:84 | tests/core_standalone/workspace_disk_fault_check.cpp | Classification table (full, permission, locked, I/O, corrupt) without paths; failed commit never "saved", head unchanged, paid work paused, retry stores once; recovery copy outside the song folder | AC03 |
| test_workspace_disk_faults (R) | tests/workspace_saving.cmake:87 | tests/workspace_qt/test_workspace_disk_faults.cpp | Real engine faults: disk full (max page count), locked, permission denied, simulated I/O, through the studio save path | AC03 |
| test_fault_disk_access (R) | tests/fault_storage.cmake:18 | tests/workspace_qt/test_fault_disk_access.cpp | Disk full and access failure during autosave; independent read-only connection checks badge invariants I1/I2 | AC03 |
| test_studio_disk_fault (R) | tests/qt/CMakeLists.txt:190 | tests/gui/test_studio_disk_fault.cpp | Real lock: badge failed with reason and actions; recovery copy loads back; retry stores once | AC03 |
| core.workspace_restore_standalone | tests/workspace_saving.cmake:101 | tests/core_standalone/workspace_restore_check.cpp | Existing target refused before reading; schema out of range refused; unreadable backup leaves no target or staging folder | AC03, AC04 |
| test_workspace_restore (R) | tests/workspace_saving.cmake:104 | tests/workspace_qt/test_workspace_restore.cpp | Verified backup restored into new folder with equal hashes; original unchanged | AC03 |
| core.workspace_archive_standalone | tests/workspace_saving.cmake:159 | tests/core_standalone/workspace_archive_check.cpp | Container round trip; existing target refused; truncated/missing end record refused; flipped byte detected with no file left | AC03, MAL |
| test_workspace_archive (R) | tests/workspace_saving.cmake:162 | tests/workspace_qt/test_workspace_archive.cpp | Real export with WAL-only versions; entries re-hashed independently | AC03 |

### Paths, names and portability (AC04, AC06)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| core.workspace_archive_import_standalone | tests/workspace_saving.cmake:174 | tests/core_standalone/workspace_archive_import_check.cpp | Hostile archives: traversal spellings, absolute/drive paths, backslashes, device names, trailing dots/spaces, symlinks/special files, case duplicates, bombs, truncation; no target or staging left after refusal | AC04, MAL |
| test_workspace_archive_import (R) | tests/workspace_saving.cmake:177 | tests/workspace_qt/test_workspace_archive_import.cpp | Real import equals source by independent reads; source and archive hashes unchanged | AC04 |
| test_fault_archive_portability (R) | tests/qt/CMakeLists.txt:38 | tests/qt/test_fault_archive_portability.cpp | Import in a separate process into a path with spaces and non-ASCII characters, other working dir and profile | AC04, AC06 |
| test_export | tests/qt/CMakeLists.txt:20 | tests/unit/test_export.cpp:81-83 | `safeFileName`: `../evil/..\name:*?.mid` -> `evil_name_.mid`, `CON` -> `_CON`, empty -> `untitled` | AC04 |
| core.r7_platform_seam | tests/core/CMakeLists.txt:1221 | tests/core_standalone/r7_platform_seam_check.cpp | Platform seam per host: non-ASCII environment round trip, directory symlink (skipped when the OS refuses it), process functions | AC04, AC06 |

### Malformed input and fuzzing (MAL)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| test_midi | tests/qt/CMakeLists.txt:20 | tests/unit/test_midi.cpp:70-110 | SMF refusals: truncated (5 forms), bad header, bad VLQ, bad status, running status at start, missing EOT, SMPTE division, too_large, too_many_events | MAL |
| test_mgl_robustness | tests/qt/CMakeLists.txt:20 | tests/unit/test_mgl_robustness.cpp | Adversarial plans and seeded mutations of every MGL fixture and compiled SMF bytes: typed refusals, no escaped exception, bounded time and diagnostics | MAL |
| test_mcp_fuzz | tests/qt/CMakeLists.txt:20 | tests/unit/test_mcp_fuzz.cpp | Every MCP tool with 48 seeded argument sets plus hostile JSON lines: contract result or typed error, server keeps serving, timeout typed | MAL |
| core.r6_mgl_grammar_fuzz, _coverage, _planted | tests/core/CMakeLists.txt:565 | tests/r6/mgl/fuzz/grammar_fuzz_*.cpp | 10 mutation classes x 50, each with expected code and line range; deterministic; planted parse exception is found | MAL |
| cli.mgl_fuzz_corpus, _bad_iterations, _missing_input, _usage | tests/mgl/CMakeLists.txt:10 | tests/cli/mgl_expect.cmake | CLI fuzz verb over corpus fixtures and its usage/refusal exits | MAL |
| cli.r6_mgl_fuzz_modes | tests/cli/CMakeLists.txt:526 | tests/r6/mgl/cli/mgl_fuzz_modes.cmake | Fuzz modes of the CLI with fixits | MAL |
| core.r6_schema_fuzz | tests/r6/toolsafety/fuzz/fuzz.cmake:9 | tests/r6/toolsafety/fuzz/fuzz_check.cpp | Property-based schema fuzzing with an independent oracle | MAL |
| governance.r6_fuzz_oracle_selftest | tests/r6/toolsafety/fuzz/fuzz.cmake:11 | same | Planted validator (maxLength ignored) is caught by the oracle | MAL |
| cli.r6_toolsafety_fuzz | tests/r6/toolsafety/fuzz/fuzz.cmake:15 | same | CLI subset against a golden | MAL |
| core.engine_robustness | tests/core/CMakeLists.txt:71 | tests/core_standalone/engine_robustness_check.cpp | Measured engine limits; announced deterministic fallbacks; strict mode keeps the error | MAL |
| core.r6_smf_plausibility | tests/core/CMakeLists.txt:1145 | tests/core_standalone/r6_smf_plausibility_check.cpp | Values at each limit no warning, one beyond exactly one named warning; import keeps values | MAL |
| cli.r6_smf_plausibility_warnings | tests/cli/CMakeLists.txt:243 | tests/cli/smf_plausibility/plausibility_warnings.cmake | Same through the CLI | MAL |
| cli.r6_brief_robustness | tests/cli/CMakeLists.txt:737 | tests/r6/metamorphic/plan_path/robustness_cli.cmake | Brief perturbations through the CLI plan path | MAL |
| cli.generate_strategy_malformed | tests/r6/end_user_paths/end_user_paths.cmake:10 | tests/r6/end_user_paths/exit_codes.cmake | Malformed strategy argument gives the documented exit code | MAL |

### Process cleanup (PROC)

| Test | Registration | Source | Asserts | AC |
|---|---|---|---|---|
| governance.job_run | tests/governance/CMakeLists.txt:664 | tests/governance/job_run_test.cmake | Killing the runner (or token wrapper) leaves no orphan: a planted writer never writes its marker | PROC |
| governance.temp_leak | tests/governance/CMakeLists.txt:733 | tests/governance/temp_leak.cmake | Representative leaking tests run in a private TEMP; count of leftovers must stay 0 | PROC |

Totals: 63 registrations mapped (counting the four kill-point shards, three grammar-fuzz and four mgl_fuzz tests
separately). By case: AC01 27, AC02 8, AC03 8, AC04 6, AC05 0, AC06 2, MAL 20, PROC 7 (a test can cover several).

Looked at and **not** mapped (musical or process-governance, not reliability): core.r6_auto_fault_locator and
governance.r6_fault_set_manifest (seeded musical faults), governance.r6_operator_skills_*, governance.r7_skills_
executables, cli.prompt_key_default/prompt_tempo_default/analyze_profile_default, governance.generated_staleness_labels,
core.r6_smf_import_*, core.smf_* export fidelity, test_smf_export_v2 (F11/F22 export contract).

## 2. Real gaps

| # | Gap | Evidence | AC | Code owner | Test owner |
|---|---|---|---|---|---|
| G1 | `writeTextAtomic` and `writeFileAtomic` rename without flushing the file to disk (no FlushFileBuffers/fsync); only the project lock file flushes (`src/workspace_qt/project_lock.cpp:166,207`). Affects .mgproj saves, export pack, candidate export, visual output; the SQLite workspace is not affected (engine durability, test_workspace_durability) | `src/core/project.cpp:105-140`, `src/midi/smf.cpp:751` | AC01 | F08 | F40 |
| G2 | No kill-during-write test for the non-workspace atomic writers (project save, export pack, candidate export, visual, key ring); the kill tests cover the workspace and the experiment journal only | name search over tests/ found none | AC01 | F08 (fault hook in the shared writer) | F40 |
| G3 | No injected write-failure (disk full / permission) test for export writers (`src/export/package.cpp`, `production_midi.cpp`, `visual.cpp`, `src/orchestration/candidate_export.cpp`); disk-fault tests cover the workspace save path only | name search found none | AC03 | F08 | F40 |
| G4 | `safeFileName` cuts at 100 **bytes** (`s.resize(100)`), which can split a UTF-8 character; no Unicode case in `tests/unit/test_export.cpp:81-83`. Two name rules exist (`src/export/package.cpp:122-143` and `src/composer/quickstart.cpp:35`); both refuse device names, but trailing-space/long-name/Unicode handling differs | code reading | AC04 | F08 (one shared name rule) | F40 |
| G5 | Export targets are not tested against a symlink or junction output folder (import side is: archive import check); only the platform seam touches symlinks and skips when the OS refuses | code and name search | AC04 | F08 | F40 |
| G6 | SMF reader refusals without a test: `midi.too_many_tracks`, `midi.tick_overflow`, `midi.meta_too_large`, `midi.sysex_too_large` (`src/midi/smf.cpp:72,93,106,120`); no hand-made malformed SMF corpus file | test_midi covers the other codes only | MAL | F10 (bounded parsers) | F40 |
| G7 | No sanitizer option or CI job (ASan/UBSan/TSan, MSVC /fsanitize) | CMakeLists.txt, cmake/, .github/workflows | AC05 | F27 | F40 (planted fault target) |
| G8 | No data-race tool on the concurrency tests (single writer queue is tested functionally only) | as G7 | AC02 | F27 (TSan job) | F40 |
| G9 | Platform coverage of the fault suites is unknown off Windows: the crash tests use TerminateProcess, and Linux/macOS registration lists were not available to the census | F05 note, configurations not covered | AC06 | F27 (CI show-only lists) | F40 |
| G10 | The independent commit oracle `governance.workspace_fault_oracle` and `governance.r6_brief_robustness_selftest` run Python; final native closure needs C++ replacements with the same fault points | tests/qt/CMakeLists.txt:76, tests/governance/CMakeLists.txt:88 | AC01, MAL | F35 / F24 (port), not F40 | F40 reviews parity |

Gap count: **10** (G1-G9 need F08/F10/F27 code or CI work; G10 is a native-closure item for F35/F24).

## 3. Corrections to the F40 note

- The F40 note said `safeFileName` does not refuse Windows device names. That is wrong: it prefixes them with `_`
  (`src/export/package.cpp:136-143`, tested at `tests/unit/test_export.cpp:82`). The UTF-8 byte cut (G4) stands.
- The durable-rename gap (G1) applies to the file writers, not to the SQLite workspace, which has its own durability
  checks.
