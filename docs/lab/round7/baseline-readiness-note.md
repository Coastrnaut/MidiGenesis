# Baseline-readiness note for the exploratory runs (research, replaces certificate B)

Owner rulings, relayed by the PM (Wed 2026-12-09, 12:05 and 12:19 EST):
- the first freeze and the paid runs before Dec 13 are an exploratory study for an internal paper;
- tonight the "Lighter check" applies: the candidate gate and three green CIs, then this note, then the PM's GO and the
  freeze;
- the holdout stays sealed, and the MG-776 holdout entries are skipped.

This note checks research's run minimums 1-4 and 7 on the candidate. No result of these runs is confirmatory.

Candidate SHA: `d477a50408c34717d60576c90b9ffc6bac817763`. Written 2026-12-09, committed 14:54 EST (c66e0ef6a); time corrected in a follow-up commit. Every check was
read-only, from git objects at the candidate and origin/main (18fe781d2 and later) and from the gate logs. Nothing was
built or run, and out/r6-holdout and its backup were not touched.

| # | Minimum | Evidence on the candidate | Verdict |
|---|---|---|---|
| 1 | One recorded build | The candidate is on origin/main. Operator contract §8 (origin/main) item 1: a dedicated detached worktree at the freeze SHA, no merge, build or edit there. Item 3: `--bin-root` equals the record's bin_root, only `<bin-root>/release/mg_evidence` is used, and MG_EVIDENCE is unset or names the frozen binary (F2-F4, MG-769 amendment 001). evidence.r6_fz01_freeze_tools passed in the gate. | pass |
| 2 | Per-run checks | Clean check: in `mg_evidence run`'s registered preflight (tools/evidence/runner_checks.h: readRegisteredTree, ignoredTreeStatus over scripts/ and tests/fixtures/, notOwnGitTree, tempInsideRepository), so run-all `--only` enforces it as well. Item 2 adds the before/after `git status --ignored` and `git diff --quiet` steps. Item 9: freeze-env written at the freeze and compared field by field before each run, with a refusal on any pinned difference. evidence.r6_freeze_env passed in the gate. | pass |
| 3 | Call provenance (FZ-06) | The run manifest records argv and run_environment (item 5). Paid calls go through `real_validation`'s wire log (rp031-protocol.md §2), with the model pinned per call, and rows 32 and 33 fix `--timeout 600` and the margin. The per-run check that each recorded call's configuration and program equal the frozen release configuration is not yet written as an operator step (FZ-06 is in steer.md:194; it is not in operator-contract §8). | condition C2 |
| 4 | Analyses fixed before looking | From cac9854ca to the candidate: frozen.json, multiplicity_registry.json, experiments-r6.md, claim-table-rules.md and freeze.py are unchanged, and runner_version is r6-runner/1.0.0 in frozen.json and kRunnerVersion. The deviation logs are append-only from cac9854ca to the candidate to origin/main, and rows 31-33 match the owner-approved texts byte for byte. studio.py changed once (note N1). | pass, with note N1 |
| 7 | Holdout sealed | 30 candidate files name out/r6-holdout. All are refusals (tools/evidence/refusals.cpp, the equiv refusal tests), "never read" statements in test headers, pins or authoring records, or the existing MG-866 seal-hash check, which is unchanged in this delta. No test reads holdout content. The run list must exclude the MG-776 holdout entries, and §8 item 4's "checked through MG-776's own verification" does not run in this window. | condition C1 |

## Conditions before the first run of record (not before the freeze)

- **C1, holdout.** The PM's run list for the window names the MG-776 holdout entries as skipped (owner ruling 12:19
  EST). The run notes say that item 4's MG-776 verification is not run.
- **C2, call provenance.** Add a per-run operator step in the run notes or checklist. Keep it outside the freeze-hashed
  docs if the freeze has already happened. The step: after each run, check that every recorded call in the run
  manifest names the frozen release configuration and program. For the paid entries, check that every wire-log line
  carries the pinned model id, `--effort medium` and `--timeout 600`. Any mismatch marks that run not_run /
  provenance_mismatch.

## Notes (informational)

- **N1.** scripts/experiments/studio.py changed at fa57165b3 (2026-12-08 19:03 EST, regen_generated after C57-C59),
  after MG-965 amendment 003 (17:08 EST) had said it "stays byte-unchanged before MG-769". The change is the
  generated `api` block only: optional keyword arguments for `album add-track` (compile_seed, song) and `auto album`
  (guard). The call-and-record runtime that amendment 003 protects (lines 60-503) is unchanged, and so is every
  existing call. That is acceptable for the exploratory runs. Engineering should add a wording note to MG-965 (the
  amendment's sentence is literally untrue).
- **N2.** Gate MG-963/20261209T185826Z: 2007/2007 and core 921/921, with no known-flaky test. The manifest and log
  sha256 values match the PM's (549ac328..., 3b22274d..., 9f007edc...), recomputed by research.
- **N3.** CI on d477a5040 passed on Windows and Linux. On macOS both test jobs passed; one compile shard was cancelled
  for runner capacity, and the owner accepted it as green.
- **N4.** E06/E29 runner_slim serial comparison: passed, with identical run folders. The new runner is about 2.5x
  slower, which is a Round 8 item. The longest research test in the gate is r7_equiv_e15 at 991 s.
- **N5.** The MG-976..982 repack was checked independently: 14,784 recorded files are identical by (entry, path,
  sha256), and the manifests are byte-unchanged.

## Verdict

**READY WITH CONDITIONS.** The freeze may proceed on `d477a50408c34717d60576c90b9ffc6bac817763`. C1 and C2 must hold
before the first run of record. The other run rules apply during the window and are checked at closeout: the attempt
ledger, hashed outputs pushed to MidiGenesis-out, recorded prompts, and the existing caps with rows 32 and 33.

## Addendum 1: new candidate 3190b5597e03c27e7654af6060f7b9c455e4675c (2026-12-09, about 16:10 EST)

The freeze on d477a5040 stopped after 38 s, with nothing built, recorded or spent: the Visual Studio generator does
not cache CMAKE_MAKE_PROGRAM, so safeguard 5 refused. The lead's mock on the candidate also showed that the freeze did
not build mg_qt_tests, which hosts real_validation. The owner's answer, via the PM: "New candidate with both fixes". This
addendum moves the note to the new candidate, and every verdict above carries over.

- **Delta d477a5040..3190b5597 (research, from git objects).** The only non-doc paths are scripts/experiments/evidence.py
  and tests/evidence/freeze_tools/freeze_tools.cmake. evidence.py changes in two ways:
  - FREEZE_TOOLS["release"] adds mg_qt_tests;
  - the new tree_make_program() takes CMAKE_MAKE_PROGRAM, or, for a Visual Studio generator,
    `<CMAKE_GENERATOR_INSTANCE>/MSBuild/Current/Bin/amd64/MSBuild.exe` only if that file exists. Otherwise it returns
    "", which still refuses. config_record and freeze_build use it.

  No specs changed. freeze.py, studio.py, frozen.json, multiplicity_registry.json, experiments-r6.md and
  claim-table-rules.md are byte-identical, and both deviation logs are append-only.
- **Gate MG-963/20261209T200610Z** on 3190b5597 (the manifest names that commit): 2007/2007 and core 921/921, with
  known-flaky empty. Research recomputed the sha256 values: manifest fc1c9791..., test-release ee46abe2..., core
  a15ca3b9..., all equal to the PM's. evidence.r6_fz01_freeze_tools, evidence.r6_freeze_env, research.r7_runner_slim
  and the governance.r6_evidence_build_record checks passed.
- **CI on 3190b5597**: Linux 48393647073 passed. Windows 48393647012 and macOS 48393646856 (attempt 2) were pending
  when this was written, and the PM confirms them before the GO.
- **Paid client.** RV is `<bin-root>/release/mg_qt_tests.exe real_validation`, frozen and hashed with the other
  release tools.
- **New pre-run condition C3 (Qt).** The frozen folder holds only Qt6Core and Qt6Sql, so mg_qt_tests loads the other
  Qt DLLs, including the TLS plugin of the paid calls, from C:/Qt/6.11.1/msvc2022_64 on PATH. At the freeze, write one
  Qt listing next to freeze-env.json: the relative path and sha256 of every Qt6*.dll in bin/ and every plugin DLL
  under plugins/, plus the Qt version, which must equal the evidence-build record's "qt" field. Before each paid
  window, recompute the listing and compare it. Any difference means not_run / provenance_mismatch. The run notes
  record the PATH, QT_QPA_PLATFORM=offscreen and TEMP/TMP outside every repository.
- **Still to record after the freeze:** the generator (CMAKE_GENERATOR from the release cache) and the MSBuild version
  from the freeze build log, the freeze-env.json sha256 and the Qt listing sha256.

**Verdict on 3190b5597: READY WITH CONDITIONS.** C1 and C2 stand (the lead's drafts verified, with C2 edits (a) and
(b) applied), and C3 is added. All three hold before the first run of record. The remaining CI results are for the PM
to confirm before the GO.

### CI classification on 3190b5597 (CI rule: no run of record before both CIs are green or classified)

- windows-ci 48393647012 failed one test, core.redaction_long_input, with "Timeout 600.01 s" (shard 5; shard 4
  cancelled). Owner, PM session: "Count as infrastructure", so it is classified as infrastructure.
- Research concurs. The delta from d477a5040 touches no src/ or redaction path. The test took 0.11 s in both local
  candidate gates and 530.75 s on d477a5040's windows-ci 48364271768. On the CI runner it sits close to its 600 s
  limit, so this is a runner-speed timeout, not a behaviour change. Follow-up for after the window: the test's CI time
  margin (an engineering item).
- The Windows rerun result: (to be added).
- macos-ci 48393646856, attempt 2: the Qt-free core passed, the full tree was in progress, and compile shard 1 was
  cancelled for capacity, which is infrastructure. The final result: (to be added).
