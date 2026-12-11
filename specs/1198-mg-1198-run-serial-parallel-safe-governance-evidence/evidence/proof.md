# MG-1198 proof (gate-opt-1198, Ninja Release, 2026-12-11 EST; a batch gate MG-1000 and paid runs were on the machine)

All runs through the test pool (`cmake/build_token.cmake -DPOOL=test`), build C:/GIT/MidiGenesis-tmp/gate-opt-1198-build
at eb0b89259.

## 20-repetition run (T009)

`ctest -R "<8 converted tests + governance.r8_serial_locks_b>" --repeat until-fail:20 -j 24 --timeout 900`:
100% tests passed out of 9 (every test 20 of 20), total 747.7 s. governance.r6_premerge_freshness took 27.7-43.7 s per
repetition beside the gate (its load-scaled budget held).

## Neighbour run and governance/docs (T010, T014)

One call, `-R "^(governance|docs|evidence)\.|^test_credentials_multikey$|^release\.offline_pre_acceptance$"
-LE tier_extended -j 24` (584 tests: the neighbour set, the converted tests and the whole `^(governance|docs)\.` set):
550/584 first run. All eight converted tests and governance.r8_serial_locks_b passed.
- governance.r8_dispositions failed on this feature's row order (rows sorted by test): fixed in fc5f346dd, passes on rerun.
- The other 33 also fail alone at -j 8 (`--rerun-failed`), so they are not load effects of this change:
  governance.r6_readme_status and governance.r6_repo_check_helpers (README record count after the MG-1198..1200
  allocation; fixed on main, 1194 records, taken in the main merge); governance.r6_evidence_build_record (EBR-007 on the
  fix/g-r8-1-census base, as recorded in MG-1197's proof); evidence.r8_sources_dispositions (citations caller fixed on
  main, b1c27f3af); the rest (operator/transcript, op_* evidence, oracle isolation, baseline fixtures, windows_only labels,
  install_without_python, offline_probe_negative, gate_evidence_negative, test_select_fixture, temp_leak, ledger record
  diff) fail in this agent tree's environment (nested configures, transcript schema and baseline files) and touch no file
  this feature changed. The batch gate is the backstop (cycle-time rule 2).

## Serial count and serial wall

| | RUN_SERIAL tests | serial wall (cost-data sum, s) |
|---|---|---|
| All registered, before | 79 | 2414.9 |
| All registered, after | 71 | 2360.7 |
| Default tier, before | 76 | 948 |
| Default tier, after | 68 | 894 |

Saving: 8 tests and about 54 s of serial wall leave the serial chain (estimate from MG-1197's cost averages, not a
measured gate). The largest remaining in-scope serial items (evidence.r7_run_entry 50 s, evidence.r6_fz01_freeze_tools
24 s) stay serial for the written reason; governance.r6_journal_kill_points_3 is MG-1200's.
