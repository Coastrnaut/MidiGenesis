# MG-570 Regression and CI - evidence

Worktree agent run, 2026-12-01, on the branch after MG-569 (based on 04673b17). Per the lead's rules this feature does
not run `scripts/run-gates.ps1`; the lead runs the native full gates. This feature adds a read-only checker for the
recorded gate evidence and the hosted CI state, and records the live verdict as found.

Built:
- `scripts/gate_evidence_check.py`: `manifests` (offline: exact 40-hex commit present in git, clean tree, step exit 0,
  log SHA-256, configure + Release build/tests + Qt-free core configure/build/tests, complete test logs), `ctest-list`
  (git archive of the commit into a new temp folder, configure only, `ctest -N` per test preset), `verify` (manifest +
  same-commit list comparison + hosted `windows-ci` run via `gh run list/view --json`, optional CI test log, JSON
  report), `--self-test` (25 planted defect classes on synthetic fixtures). Exit 0 verified, 1 refused, 2 tool/input
  failure.
- CTest `governance.gate_evidence` (offline `manifests` on the latest recorded gate) and
  `governance.gate_evidence_negative` (self-test). No network in CTest.
- `docs/guides/regression-and-ci.md` (lead procedure and rules; CI scope: Qt 6.11.1, Release tests only, no core job);
  research note `docs/round3/research/mg-570-regression-and-ci.md`; sources S940 (ctest -N), S941 (SKIP_RETURN_CODE),
  S942 (gh run view) in `docs/research/sources.json`, `source-register.md` and the Round 3 review inventory; feature
  map rationale rows for MG-568 and MG-569 (no new sources).

Files:
- `red-phase.log`: the self-test against a stub whose rules found nothing: 24 of 25 planted defects undetected, exit 1.
- `manifests-latest3.log`: the three latest recorded gates (MG-546 b3ad3daf, MG-541 d6ad356d, MG-461 10b70b66):
  exact commits in history, clean trees, all log hashes match, Release + core steps present, 769/363, 789/368 and
  837/389 tests complete - OK.
- `ctest-list-10b70b66.txt` (+ `.log`): registered tests at 10b70b669f5f214a8bbad957b470e74fde90dbe6, the latest gated
  commit (MG-461 gate 20261201T165902Z): windows-msvc-release 837, windows-msvc-core-debug 389, windows-msvc-core-release
  388. Nothing was built.
- `verify-MG-461-20261201T165902Z.json` / `.log`: actual live verdict **refused** (exit 1). The native gate is complete:
  its 837 Release and 389 core test names equal the registered lists exactly (0 missing, 0 extra). The hosted CI run of
  that commit (46697726807) concluded `failure`: job build-test, step "Test Release (headless)": 834/837 passed;
  `test_accessibility_review` failed and `test_accessible_alerts` and `test_layered_roll_accessibility` crashed
  (SEGFAULT) on the hosted runner, while the same tests passed in the native gate. The CI test log's 837 names equal the
  registered Release list (no missing tests on CI either).
- `ci-46697726807-test-step.txt`: the ctest lines (result lines and summary) filtered from
  `gh run view 46697726807 --log-failed`; GitHub log prefixes are stripped by the checker.
- `ci-run-list-main.json`: snapshot of the 15 newest `windows-ci` runs on main at the time of checking: none succeeded;
  the runs inspected from 18:19 UTC on (46713417639, 46720723152, 46732928204, 46741972350) fail in "Install Qt 6.11 (MSVC x64, cached)" (aqtinstall 3.3.0: "Failed to locate
  XML data for Qt version '6.11.1'"), before any build or test.
- `ctest-governance-docs.log`: `^(governance|docs|research)\.` suite of the final worktree state (all three features): 68/68 at -j 6.

Findings for the lead (not fixed here; CI files are outside this feature's scope and a fix could not be verified
without pushing):
- Hosted CI cannot install Qt 6.11.1 with the pinned `aqtversion: ==3.3.*` of jurplel/install-qt-action; every run
  inspected since 18:19 UTC fails at that step, and none of the 15 newest runs on main succeeded.
- Before that, CI at 10b70b66 showed three accessibility GUI tests failing or crashing on the hosted runner only.

Not run, not claimed: the native full gate (lead); a successful same-commit CI verdict (none exists).
