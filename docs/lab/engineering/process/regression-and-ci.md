# Regression and CI evidence (MG-570)

How a batch of features is regression-tested on native Windows, on the Qt-free core and on hosted CI, and how the
recorded evidence is checked so that nothing passes on a missing test. The checker is read-only:
`mg_repo_check gate-evidence` (driven by `cmake/GateEvidence.cmake`, which runs git and, with `-DCI=ON`, `gh`; MG-858
ported it from Python) never runs a gate, never writes the ledger and never triggers or re-runs CI.

## 1. Native gate (lead)

From a clean merged `main`:

```powershell
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-XXX `
    -DGATE_STEPS=configure,build-release,test-release,core-configure,core-build-release,core-test-release -P cmake/gate.cmake
# or, with the inputs in MG_GATE_* environment variables (MG_GATE_FEATURE, MG_GATE_STEPS, ...):
cmake --workflow --preset gate
```

The gate runner `cmake/gate.cmake` (MG-841; the PowerShell runner was removed by MG-869) writes `.autonomy/evidence/MG-XXX/<run>/manifest.json` with the exact commit, the dirty flag, and per
step the command, exit code, log path and log SHA-256. These six steps are also the default when `GATE_STEPS` is omitted.
The local gate does not compile Debug (owner, 2026-12-04): the CI `build-debug` job is the Debug compile check, and
`build-debug` stays available as an optional step. Debug tests are not run (owner rule).

### Gate in a dedicated worktree

So that `main` can keep moving (merges, ledger commits, pushes) while a gate runs, the gate can run in its own
persistent worktree, pinned at one commit (owner, 2026-12-04):

```powershell
# pin at the current main HEAD, default worktree .claude/worktrees/gate
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-XXX -DGATE_WORKTREE=ON -P cmake/gate.cmake
# pin at a given commit and/or use another worktree path
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-XXX -DGATE_COMMIT=<sha> -DGATE_WORKTREE=<path> -DGATE_STEPS=... -P cmake/gate.cmake
# resume a failed run at the commit it tested, wherever main is now
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-XXX -DGATE_WORKTREE=ON -DGATE_RESUME=<run> -P cmake/gate.cmake
```

- `GATE_WORKTREE=ON`, `GATE_WORKTREE=<path>` or `GATE_COMMIT=<rev>` selects this mode. `GATE_COMMIT` defaults to
  `main` (resolved to its full commit when the gate starts); the worktree defaults to `.claude/worktrees/gate` of the
  checkout that runs the script.
- The first run creates the worktree (`git worktree add --detach`), so its first build is cold. Later runs reuse it and
  its `build/` trees: `git checkout --detach <commit>` rewrites only the files that differ, so builds are incremental.
  A worktree with tracked changes is never moved; the gate refuses instead.
- Every step runs in the gate worktree. After each step the run directory is copied into this checkout's
  `.autonomy/evidence/MG-XXX/<run>/` (untracked until the lead commits it) with the same relative log paths and
  hashes. The manifest's `source_revision` is the pinned commit, `worktree_dirty` is measured in the gate worktree,
  and `gate_worktree` names the worktree.
- The script prints the record command, run in this checkout:
  `mg_ledger record MG-XXX .autonomy/evidence/MG-XXX/<run>/manifest.json`. The pinned commit is an
  ancestor of the later `main`, so `mg_ledger validate` accepts it. Stale evidence is judged by comparing the content
  of `spec.md`/`plan.md` at the pinned commit with HEAD, not by where HEAD is.
- `GATE_RESUME=<run>` takes the commit from that run's manifest. If `GATE_COMMIT` names another commit, the resume is
  refused.
- In both modes `GATE_RESUME=<run>` also reuses the step list recorded in the run's manifest (`requested_steps`; older
  manifests: the steps they recorded), so a resume without `GATE_STEPS` never falls back to the default list. If
  `GATE_STEPS` is given with `GATE_RESUME`, it must name the same list, otherwise the resume is refused.
- `governance.r6_gate_workflow_manifest_equal` and `governance.r6_gate_workflow_resume` run the runner on temporary
  repositories with the `pass-probe` and `fail-probe` steps (gate worktree, pinned commit, refusals and the resume step
  list). The harness of the former PowerShell runner was retired by MG-869
  (docs/lab/engineering/rounds/closed-notes.md).

### Ninja gate (MG-1202)

A gate can build and test on the Ninja presets with the shared sccache cache instead of the Visual Studio presets.
Chore C38 added the switch and MG-1202 completes it.

- **Precondition (CLAUDE.md slot rules).** One batch gate must pass on Visual Studio with the Ninja merge in place
  before gates move to Ninja. It did: gate G-R8-10 passed all six default steps at
  `280442f82205e9a03d2c0e1e5ad5ff2babd1d645` with a clean worktree. Its manifest is
  `.autonomy/evidence/MG-1000/20261212T030308Z/manifest.json` in the main-merge checkout.
- **Run it from a checkout at the candidate commit.** `cmake/gate.cmake` takes its step definitions from the checkout
  that runs it, not from the pinned `GATE_COMMIT`. A gate started from an older or newer checkout can run steps that
  differ from the candidate's own. A later backlog item will make the gate re-run itself from the pinned commit. Until
  then, check out the candidate first:

  ```powershell
  git -C <checkout> checkout --detach <candidate sha>
  cd <checkout>
  cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-XXX -DGATE_WORKTREE=ON -DGATE_COMMIT=<candidate sha> `
      -DGATE_PRESET_FAMILY=windows-msvc-ninja -P cmake/gate.cmake
  # workflow form: MG_GATE_PRESET_FAMILY=windows-msvc-ninja (with MG_GATE_FEATURE, ...) cmake --workflow --preset gate
  ```

- **What changes.** The configure, build, test and core steps use the `windows-msvc-ninja` presets, and each one runs
  inside the MSVC developer environment (`cmake -P cmake/msvc_env.cmake -- <command>`). The install, stage, cpack and
  zip-check steps stay on the Visual Studio family (`windows-msvc`). The manifest then has the line
  `"preset_family": "windows-msvc-ninja"` right after `"kind"`. A Visual Studio gate writes no such line, so its
  manifest is unchanged. A run cannot be resumed with a different family.
- **Pinned files.** When every step has passed, the gate writes `pins-digest.txt` into the run folder. It holds one
  line per file listed in `tests/fixtures/pins-manifest.json`: the file's SHA-256 (with Windows line ends counted as
  plain line ends) and its path.
- **Prove the results match.** After the Ninja gate, compare it with a Visual Studio gate run of the same commit:

  ```powershell
  cmake -DPARITY_VS=.autonomy/evidence/<feature>/<VS run> -DPARITY_NINJA=.autonomy/evidence/<feature>/<Ninja run> `
      -P cmake/gate_family_parity.cmake
  ```

  It passes (`family-parity: PASS`) only when all of the following hold:
  - both runs tested the same commit, with a clean worktree and every step passed;
  - every test in each test step has the same final result in both runs;
  - the pinned files are the same in both runs and match the committed files;
  - every property-check test in the pins manifest and every test with "golden" in its name passed in both runs.

  A required test that ran in neither gate is listed but does not fail the check. A Visual Studio run folder from
  before MG-1202 has no `pins-digest.txt`; for it, the committed files are used and the report says so. The report is
  written to `family-parity.txt` in the Ninja run folder. `governance.gate_family_parity` and
  `governance.gate_preset_family_manifest` test all of this on planted runs.
- **Recording.** `mg_ledger record` reads the Ninja manifest as it reads any other. The recorded-gate check
  (`mg_repo_check gate-evidence`, section 2) accepts a manifest that names `windows-msvc-ninja` only if its steps ran
  the Ninja presets. It compares the test logs with the `ctest -N` lists of the Visual Studio presets that have the same
  names, because both families register the same tests.

## 2. Check the recorded gate offline

```powershell
$rc = "build/windows-msvc/Release/mg_repo_check.exe"
cmake -DMG_RC_EXE="$rc" -DROOT="$PWD" -DMODE=manifests -P cmake/GateEvidence.cmake   # latest gate of a passing ledger record
cmake -DMG_RC_EXE="$rc" -DROOT="$PWD" -DMODE=manifests -DARGC=2 -DARG0=--manifest `
    -DARG1=.autonomy/evidence/MG-XXX/<run>/manifest.json -P cmake/GateEvidence.cmake
```

Refused when: the commit is not a full 40-hex commit in the history; the tree was dirty; a step exited non-zero; a log
is missing or its SHA-256 differs; configure, Release build, Release tests, core configure, core build or core tests
is missing (core steps must name a `windows-msvc-core-` preset); a test log's summary is not 100 %, its distinct result
lines differ from the summary count, or a result is not run, skipped, disabled, failed or timed out. CTest runs this on
every Release test run (`governance.gate_evidence`), so a bad recorded gate fails the suite.

## 3. No pass on missing tests

```powershell
cmake -DMG_RC_EXE="$rc" -DROOT="$PWD" -DMODE=ctest-list -DARGC=4 -DARG0=--revision -DARG1=<gated commit> `
    -DARG2=--out -DARG3=list.txt -P cmake/GateEvidence.cmake
```

This exports the gated commit with `git archive` into a new temporary folder, configures the `windows-msvc` and
`windows-msvc-core` presets there (nothing is built) and writes the `ctest -N` names of the
`windows-msvc-release`, `windows-msvc-core-debug` and `windows-msvc-core-release` test presets. `verify` compares each
gate test log with the list of its preset: a registered test absent from the log, or a logged test that is not
registered, refuses; a list made at another commit refuses; no list refuses.

## 4. Hosted CI of the same commit

```powershell
cmake -DMG_RC_EXE="$rc" -DROOT="$PWD" -DMODE=verify -DCI=ON -DARGC=6 -DARG0=--manifest `
    -DARG1=.autonomy/evidence/MG-XXX/<run>/manifest.json -DARG2=--ctest-list -DARG3=list.txt -DARG4=--out `
    -DARG5=report.json -P cmake/GateEvidence.cmake
```

`-DCI=ON` reads the `windows-ci` workflow for the gated commit with `gh run list` / `gh run view --json` (read-only,
the owner's authenticated `gh`); `--ci-json FILE` (as an ARG) reads saved data instead. The newest completed run must be
`success`, every job successful and the step "Test Release (headless)" successful; a missing, unfinished, cancelled or
failed run refuses, and other runs of the commit are listed in the report. With `--ci-log FILE` (the build-test job
log from `gh run view <id> --log --job <job>`) the CI test log is checked against the Release list as well.

Hosted CI scope (owner decision): Windows 2022 runner, MSVC 2022, Qt 6.8.3 (`.github/workflows/windows-ci.yml`; the reference host uses
Qt 6.11.1); Debug is
compiled in its own job and not tested; Release tests run; the Qt-free core job (`build-core-debug`) only compiles the Debug core and runs no tests, so core
test evidence comes from the native gate. A pushed commit whose CI run was cancelled by a newer push has no CI verdict of its own.

CI compiler cache (owner, 2026-12-04): the `build-test` and `build-debug` jobs configure with the CI-only
`windows-msvc-ci-ninja` presets (Ninja Multi-Config inside a `vcvars64` developer environment) and set
`MIDIGENESIS_SCCACHE=ON`. They download sccache at the version pinned in the workflow and check the archive's SHA-256
before use. The cache lives in the GitHub Actions cache service (`SCCACHE_GHA_ENABLED`). If that service fails,
the job compiles without the cache. `sccache --show-stats` prints hits and misses in each job. Debug uses embedded
`/Z7` debug information while the cache is active. The Qt-free Debug core job keeps the Visual Studio generator.
Local builds and gates never download sccache. CI timing before and after is measured later from real runs.

## 5. What "verified" means

Exit 0 and verdict `verified` only when all of sections 2 to 4 hold for one commit. Exit 1 lists every finding as
`REFUSED ...`; exit 2 means the input could not be read or `git`/`gh`/`cmake` failed, which is never a pass. Keep the
report, the list and the console output with the batch evidence.

## 6. Ledger rules after a gate

A spec or plan edit after the gated revision makes the evidence stale (`mg_ledger validate`: "stale evidence"). A pure
wording change does not need a new gate (owner, 2026-12-04):

```powershell
mg_ledger wording MG-XXX --note "clarified FR-004 wording; no requirement change"
```

`wording` is refused unless `spec.md` has exactly the same set of `FR-###` and `SC-###` identifiers as at the gated
revision (the text may change, the identifiers may not). It stores the note with the git blob hashes of the current
`spec.md` and `plan.md` (the hash of the working file, which equals the committed blob once the edit is committed, so
the note can be made before or after committing the edit). `validate` then accepts the drift only while both files
still have the noted hashes and the identifier set is unchanged; any further edit needs a new note, and a note made for
another gated revision does not count.

### Folder moves: `mg_ledger repath` (chore C39, 2026-12-07)

When an archive folder moves (owner decision 2026-12-07: research's paper archive folders move and every reference is
updated, gated `specs/` folders included), record each path substitution once:

```powershell
mg_ledger repath --from paper/lit --to paper/evidence/literature --note "owner 2026-12-07: paper archive folders move (research move plan)"
```

The pair is stored in the ledger's top-level `path_repins` list (`from`, `to`, `note`, `utc`). The frozen-spec checks
(`FROZEN-DRIFT` in `mg_ledger lint` and `mg_ledger premerge frozen`, `STALE` in `mg_ledger premerge check`, and the
"stale evidence" rule of `mg_ledger validate`) then accept a changed file (status M) in a passed feature's spec folder
when replacing every recorded NEW by its OLD gives back the gated blob byte for byte. Rules:

- Matching is substring replacement where the match must be followed by a character outside `[A-Za-z0-9_-]` or by the
  end of the text, so `paper/lit` covers `docs/lab/paper/lit/...` and `paper/lit/...` but never `paper/literature`.
  Pairs are reversed longest `to` first.
- Any other difference (one changed word) is still drift. Added, removed and renamed files are not covered; a
  wording note still covers a real wording change of spec.md/plan.md. `validate` compares the committed (HEAD) file.
- `repath` refuses a NEW that already occurs in any gated spec file at its gated revision (the reversal would be
  ambiguous), a second pair with the same NEW, a path without `/`, and, by owner rule ("dont touch the experiment
  registration"), any OLD or NEW that is, contains or is part of a registration path: `scripts/experiments/frozen.json`,
  every tracked `*frozen.json`, every tracked path named inside one of those files (e.g. the claim-table rules and
  `scripts/experiments/multiplicity_registry.json`), `docs/lab/round6/experiments-r6.md` (the entries frozen.json
  hashes), `docs/lab/paper/v2/deviation-log.md` and `docs/lab/paper/deviations.md`, and any name containing
  `frozen.json`, `deviation-log`, `deviations.md`, `experiments-r6.md`, `multiplicity_registry` or
  `claim-table-rules`. A registration file never matches through a repath, and `validate` reports a recorded pair
  that breaks these rules.
- `premerge check` takes the pairs from the base ledger and from the branch's own ledger, so the move branch records
  its pairs together with the move; `premerge frozen`, `lint` and `validate` read the ledger they check.
- Only these spec-folder checks read `path_repins`. Other governed files (the plan documents, `ledger-append.json`,
  the ledger's own text, style-band sources) are not frozen by these checks; their own governance tests still apply
  and must pass with the moved paths.

After the move, confirm the registration is byte-identical to the last commit before it:

```powershell
mg_ledger registration-unchanged --base <commit-before-the-move>
```

It prints `OK registration unchanged: ...` (exit 0), or one `REGISTRATION-CHANGED <path> (...)` line per changed,
added or removed registration file and a `FAIL` line (exit 1). It is a lead command, not a CTest, because a gate has no
stable pre-move base; CTest `governance.r6_ledger_repath` covers it on planted repositories.

A feature that is `pass` is never moved back to another state: `mg_ledger set MG-XXX <state>` is refused and points
to a new MG ID or the next round. Only the owner can override it with `--reopen-owner "<reason>"`; the reason is kept
as a note and appears in the owner review.

## 7. Load-robust tests and temporary folders

Batch gates run ctest with `--repeat until-pass:2` while up to five agent builds and other test runs share the
machine. A test that fails twice blocks the whole batch, so a test must not fail just because the machine is busy
(chores C8 to C11, 2026-12-06). Keep what a test checks; change how it measures.

- **No bare wall-clock limits.** Bound the CPU time of the work instead (`mg::test::threadCpuMs()` in
  `tests/support/mg_test_timing.h`), or scale the limit by a load probe measured in the same run (the pre-merge hook
  limit in `tests/r6/process/planted.cmake`: 10 s times the slowdown of 10 git starts, never below 10 s).
- **Latency and responsiveness checks measure again.** A wall-clock latency (a heartbeat gap, a submit time, a
  polling interval) is a best of three: the check fails only when every try misses the bound. A real block misses it
  every time.
- **Wait for an eventual state, do not sample once.** In Qt tests use `QTRY_VERIFY_WITH_TIMEOUT` /
  `QTRY_COMPARE_WITH_TIMEOUT` for "becomes true" checks, never `qWait(n)` followed by one `QVERIFY`. Remove races with
  debounced timers from the setup (for example a window large enough that automatic panel folding never runs).
- **Deadlines in the code under test.** A tool call with a 10 s deadline (`ToolContext::deadline`) can stop early on a
  busy machine; a test that compares seeded results raises the budget (`McpWorkspaceFixture::setToolBudget`).
- **Process start failures.** A child that ends with 0xC0000142 or 0xC000012D and printed nothing never ran; drivers
  start it again, at most three starts (`tests/journeys/journeys.cmake`, `mg_ledger bind`).
- **TIMEOUT.** Set a test's `TIMEOUT` to several times its time under gate load (the gate logs show it), and say so
  in a comment. Subprocess bounds inside a test stay below the ctest `TIMEOUT`.
- **RUN_SERIAL** is for tests that share files or a single resource with other tests of the same ctest run (the
  studio window and its transport, a fixed scratch folder, the leak count). It does not protect against other slots or
  gates on the machine, so it never replaces the measures above. Prefer **RESOURCE_LOCK `<name>`** when only a few
  tests share one resource, so the rest of the suite keeps running in parallel, and **PROCESSORS `<n>`** for a test
  that starts several busy processes.

Temporary folders (chore C11): every test, driver and harness removes the temporary folders it makes when it ends,
pass or fail, read-only files included.

- C++: `mgtest::ScopedTempDir` or `mgtest::cleanupTemp()` (`tests/support/mg_temp_dir.h`); `mg_repo_check` checks
  use `TempTree`, or the job driver's `<work>/scratch` when they exit between job rounds (`std::exit` runs no
  destructors).
- Python: `cleanup_temp()` from `tests/r6/runner/tmpclean.py`; never `shutil.rmtree(path, ignore_errors=True)` on a
  temporary folder (it silently leaves folders holding read-only git objects). `tempfile.TemporaryDirectory` is fine.
- CMake drivers: put scratch folders under the build tree, or `file(REMOVE_RECURSE)` what they made in `$ENV{TEMP}`.
- `MG_KEEP_TEMP=1` keeps the folders for debugging a failure (and skips the leak count).
- CTest `governance.temp_cleanup` (`mg_repo_check temp-cleanup`) flags new temporary folders without a removal path;
  `governance.temp_leak` runs formerly leaking tests against a private temporary folder and fails when anything is
  left in it.

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

## Proposal: Debug compile checks nightly instead of per push (chore C54, owner decision pending)

Status: proposal only, not active. CLAUDE.md says "CI keeps the Debug compile check for the full and the core build",
and the owner has not approved moving it off the per-push path. Chore C54 therefore keeps `build-debug` and
`build-core-debug` on every push (parallel, build only, `build-debug` through sccache) in `.github/workflows/windows-ci.yml`.

### What would change

The two Debug jobs move into a separate workflow, `.github/workflows/windows-ci-debug.yml`, that runs:

- nightly (06:00 UTC, 01:00 US Eastern), on the newest main;
- on `workflow_dispatch`;
- on pushes to main that touch the build description: `CMakeLists.txt` (any level), `cmake/**`, `CMakePresets.json`.

`windows-ci.yml` would then keep only `build-release`, the 8 test shards and `test-summary`.

### Why

- Per push, the Debug checks cost two extra Windows runners for 10-50 minutes (50 min when sccache is cold after a
  widely included header change), and the core Debug job (Visual Studio generator, no cache) about 20 minutes.
- Debug-only compile errors are rare; most come from build-description changes, which the path filter still catches
  per push.
- The risk: a Debug-only break from a source change (for example code under `#ifndef NDEBUG`) is found up to a day
  later instead of on the push.

### The workflow (copy into `.github/workflows/windows-ci-debug.yml` to switch; then delete the two jobs from windows-ci.yml)

```yaml
name: windows-ci-debug
on:
  schedule:
    - cron: '0 6 * * *'
  workflow_dispatch:
  push:
    branches: [main]
    paths:
      - '**/CMakeLists.txt'
      - 'cmake/**'
      - 'CMakePresets.json'
permissions:
  contents: read
concurrency:
  group: windows-ci-debug-${{ github.ref }}
  cancel-in-progress: true
jobs:
  build-debug:
    # the build-debug job of windows-ci.yml, unchanged
  build-core-debug:
    # the build-core-debug job of windows-ci.yml, unchanged
```

### Decision needed

Owner: keep the Debug checks per push (current, C54), or switch to the nightly workflow above. Either is reversible by
moving the two jobs back.
