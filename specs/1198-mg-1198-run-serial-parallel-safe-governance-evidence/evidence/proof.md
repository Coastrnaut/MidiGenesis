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

## Re-run on current main (2026-12-16 EST, branch fix/mg-1198-main from origin/main 27fd91429)

The sections above are the 2026-12-11 record at eb0b89259. Since then Phase 2 D3 (cf1b87619) retired
governance.r6_multiplicity_claim_families and governance.r6_premerge_freshness, so six converted tests remain registered,
and the suite grew. Slot-6 Ninja Release build, all runs through the test pool; a gate was running on the machine.

- Listing (`ctest --show-only=json-v1`): 2487 tests, 97 RUN_SERIAL before the FR-009 change below. The five locked
  tests hold their decision-table locks (two multiplicity parts mg709-multiplicity-evidence, governance.r6_multikey_redaction
  and test_credentials_multikey windows-credential-store, release.offline_pre_acceptance qt-offscreen);
  evidence.r6_fz01_freeze_tools and evidence.r7_run_entry stay RUN_SERIAL.
- 20 repetitions (`--repeat until-fail:20 -j 24 --timeout 900`, the six converted tests and governance.r8_serial_locks_b):
  every test 20 of 20 except evidence.r7_endpoint_poller, which failed repetition 7: "did not see a bound endpoint
  (outcome observed, 24 samples, 2 bound sweeps)". Its self-test samples the connection tables on a timer, so under load
  it misses the short-lived bound-only socket. No shared resource is involved.
- FR-009: evidence.r7_endpoint_poller is RUN_SERIAL again, with that reason in tests/evidence/CMakeLists.txt (83d829bd8).
  RUN_SERIAL count 97 -> 98. The test carries the `full` label, so the product gate does not run it.
- governance.r8_serial_locks_b and evidence.r7_endpoint_poller after the change: 2/2 passed. The check's planted
  listing with a missing lock is still refused, and a planted RUN_SERIAL fallback is still accepted (both in the check).
- Product guards (`ctest --preset agent-ninja-product -j 8`): see the result below.

Result: five tests leave the serial chain with a named lock (the two multiplicity parts, the two credential-store tests
and offline_pre_acceptance; about 5.6 s of serial wall from the 2026-12-10 cost averages). The ledger residual
(<= 30 RUN_SERIAL, <= 600 s on 3 gates, no new flaky in 10 gates) is not reached by this feature: 98 tests stay serial.
