# Research: MG-992 portable tests

## R1 Skip mechanism off Windows
- Decision: CTest `DISABLED TRUE` plus a custom test property `MG_SKIP_REASON`, set after registration.
- Rationale: CTest reports a disabled test as "Not Run (Disabled)", never passed or failed, and the run's exit code
  stays 0. Custom test properties appear in `ctest --show-only=json-v1` (verified on CMake 3.31 on this host with a
  scratch project), so the reason is machine-readable. No add_test call changes.
- Alternatives: replacing the command with a skip script plus `SKIP_RETURN_CODE` (needs each add_test edited, and a
  test cannot be re-registered under the same name); not registering the test off Windows (silent, no reason).

## R2 Which tests are Windows-only
- Decision: first registry = `test_transcript_dpapi` (Windows DPAPI), `governance.job_run` (Win32 job-object runner;
  its non-Windows branch printed a different pass line and would fail on Linux), `governance.r6_ledger_cpp_bind_start_failure`
  (the Windows process start-failure status; its non-Windows branch printed the pass line).
- Rationale: inspection of the 139 test sources that mention Windows-specific names showed that the others either
  already branch on the host with real checks on both sides (build_token, compiler_cache, sccache_optin, lab_bin,
  owner tools, perf runners), are registered only inside Windows CMake branches (perf stress tools, projectM stubs),
  or skip a single function with QSKIP and a reason (transcript controls). Tests whose Linux failure would be a
  product portability defect are not hidden behind the label.
- Alternatives: labelling every test that names `.exe` (would hide real portability defects).

## R3 Where the check lives
- Decision: `mg_repo_check windows-only-labels` with self-test planted cases; driver in CMake.
- Rationale: CLAUDE.md tooling rule and the MG-836 convention (new repository checks are subcommands); the
  test-honesty check already reads the same listing format.

## R4 Linux verification
- Decision: unverified on this host (no Linux compiler); the MG-993 CI job is the first Linux run; follow-up defects
  get scoped ids (MG-994..MG-999 for freeze-critical ones).
