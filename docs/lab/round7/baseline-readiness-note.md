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
- The Windows rerun, 48393647012 attempt 2: SUCCESS (checked with gh).
- macos-ci 48393646856, attempt 2: the Qt-free core passed, the full tree was in progress, and compile shard 1 was
  cancelled for capacity, which is infrastructure. Final (checked with gh): both test jobs passed (full tree Qt 6.8.3 AppleClang, Qt-free core), compile shards 0/3 and 2/3 passed, and shard 1/3 was cancelled (capacity, infrastructure, the same pattern as on d477a5040). All three CIs have concluded.

## Addendum 2: the freeze is recorded; C1-C3 confirmed (2026-12-09, research)

- **Freeze.** Freeze commit 3190b5597. The record commit 3b30d4a9b is on origin/main, and its only non-doc changes are
  none: it touches docs and records only. bin_root is `out/r6-evidence/3190b5597...`, the execution worktree is
  freeze-mg769 (detached), and source_commit is 3190b5597.
- **Hashes recomputed by research** (committed blobs): evidence-build.json 43dd397e..., freeze-env.json 0e65b221...
  and qt-listing.txt 3aa654f4..., all as the lead reported. freeze-env's evidence_build_sha256 equals 43dd397e...,
  and its root_head and record_source_commit equal 3190b5597.
- **Frozen binaries on disk** (sha256 read by research; nothing was run): mg_evidence 07c1b190..., mg_evidence_poll
  ed9eb762..., mg_repo_check a934605b... and mg_qt_tests 379ee276.... Each equals the evidence-build record's
  binary_sha256.
- **Build facts:**
  - generator Visual Studio 18 2026;
  - MSBuild 18.11.1-1.26513.3+940033be3 (from the freeze build log, lead);
  - make_program "MSBuild.exe" in the record and in freeze-env;
  - MSVC 19.51.36260.0;
  - Python 3.12.10 (interpreter sha256 4d6f5f81..., -I, bytecode off);
  - ucrtbase 10.0.26100.10248.
- **C3, Qt:** qt-listing.txt holds Qt 6.11.1 with 266 DLLs (86 under plugins/, including platforms/qoffscreen and
  tls/qschannelbackend). The record's "qt" field is a flag, so the version was checked against the build tree's
  Qt6Core (6.11.1); it matches the listing. CONFIRMED.
- **C1, run list:** E43 and E63 are not_run / holdout_sealed, and the item-4 sentence is present verbatim. CONFIRMED.
- **C2, provenance checklist:** it includes edit (a) (requested and served model ids equal the pin) and edit (b) (effort
  and timeout checked in result.json or the run record), plus the Qt listing step. CONFIRMED.
- **No-send checks from the frozen folder (lead):**
  - spend-total: research 59.320934 / 500, combined 59.228136 / 1000, 5 live keys (active key-1), hard stop
    2026-12-12 23:59 EST;
  - `connect --pin-model claude-opus-5-5 --share research --preflight yes`: ready, nothing sent.
- **CI rule.** Linux 48393647073 passed. windows-ci 48393647012 has one test timeout, classified as infrastructure (owner
  ruling, above); its rerun is in progress. macos-ci 48393646856 attempt 2 is in progress, with the core-only part
  passed. Windows is the platform of record and is classified, so the first runs may start. If macOS or the Windows
  rerun fails on a real test, research and the PM assess it before the next release.

**Research releases the window: C1, C2 and C3 hold on freeze 3190b5597.**

### T017 rebuild (PM, 2026-12-09; informational)

- `build-freeze --rebuild` ran 16:26:44-16:39:10 EST into `...-rebuild-1`, with the bin-root untouched. Outcome
  rebuild_matches, problems []. Every version field matches: Release, MSVC 19.51.36260.0, "midigenesis 0.1.0", fp_mode
  precise, qt true.
- Binary sha256: 1 of 8 is identical (mg_evidence_poll), and 7 differ, as the record's SHA_NOTE expects (MSVC embeds
  paths and timestamps).
- Consequence for the exploratory record: the build is not byte-reproducible, so the frozen bin-root bytes are the
  only exact identity of what ran.
  - Every run of record must use the bin-root binaries, whose sha256 are in the record (minimum 1).
  - The bin-root release folder, the record and freeze-env.json go to the private MidiGenesis-out repository with the
    run outputs, so that a later reproduction can use the same bytes.
  - Byte-reproducible builds are a Round 8 engineering item (the byte-reproducible build item (F27 notes; no MG id yet)). Note: /Brepro is already set at the freeze (cmake/MidiGenesisCompilerFlags.cmake:28, 50, 52), so the remaining causes are build paths (/pathmap, /d1trimfile, PDB paths) and timestamps in resources or generated files.
- Addition (PM, lead): `<bin-root>/release` holds 10 programs, the 8 recorded tools plus mg_core_tests and
  sample_extension, and also DLLs (Qt6Core, Qt6Sql, the projectm stubs) that the record does not hash. Research's
  condition: write a sha256 manifest of every file in that folder before the first run, compare it before each window
  as for C3, and check the custody copy against it at the end. Byte-reproducible builds are tracked as the byte-reproducible build item (F27 notes; no MG id yet).
- Release-folder manifest: cddd8b152 (on origin), `bin-root-release-manifest.txt`, blob sha256 f3557d99..., 46 files.
  Research re-hashed all 46 files on disk: 0 mismatches, and exactly 46 files are present. The folder carries its own
  Qt (windeployqt), so the frozen programs load Qt from the program folder first. That folder is covered by this
  manifest, and the Qt install, including platforms/qoffscreen under QT_QPA_PLATFORM=offscreen, is covered by C3. Both
  are compared before each window.
