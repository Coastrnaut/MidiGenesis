# Implementation Plan: Evidence build freeze

**Branch**: `spec/mg-769-evidence-freeze` (specify..analyze); implement on a build-slot branch | **Date**: 2026-12-06 |
**Spec**: [spec.md](spec.md)

## Summary

Script plus record. A stdlib Python command, `python -I scripts/experiments/evidence.py build-freeze`, checks the
freeze preconditions (every ledger predecessor of MG-769 and every id of the freeze-preconditions record passed with a
gated revision that is an ancestor of the freeze commit; parser inputs merged or excluded; clean main commit), creates
a detached worktree at the freeze commit, configures and builds the three named configurations once into
`{main}/out/r6-evidence/<commit>/` (below-normal priority, `-j 8`), reads each tree's `--version --json` and
CMakeCache flags, git, the R6-004 fixture manifest and the R6-245 hash file, and writes
docs/lab/engineering/rounds/round6/evidence-build.json. A companion command, `evidence.py build-check
record|after-products|configurations`, holds the three governance checks; three CTest tests run it on planted roots
(self-tests) and on the real repository. No product C++ or CMake change, so the Qt-free core is untouched and the
freeze commit is the main commit merged into the feature branch right before the freeze, once every precondition
holds (spec FR-012; the Step 0 merge of a pipelined implement is not the freeze commit).

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only; experiment and paper-evidence pipeline exception)
**Primary Dependencies**: git (worktree, merge-base, log), CMake with the committed `windows-msvc` and
`windows-msvc-core` configure presets, the R6-003/R6-061 `--version --json` of each CLI, the MG-666 runner function
`check_evidence_build` (scripts/experiments/run_experiment.py)
**Storage**: record docs/lab/engineering/rounds/round6/evidence-build.json (committed); freeze-preconditions record
docs/lab/engineering/rounds/round6/evidence-build-preconditions.json (committed, written by this feature); binaries,
build trees and logs under `{main}/out/r6-evidence/<commit>/` (gitignored); evidence
`.autonomy/evidence/MG-769/evidence-build-check.json` (never committed by agents)
**Testing**: CTest `governance.r6_evidence_build_record`, `governance.r6_evidence_build_after_products`,
`governance.r6_evidence_build_configurations` (planted git repositories, ledgers and records in a scratch folder under
the build tree; the configurations test also uses the slot's Release CLI binaries)
**Target Platform**: native Windows x64, MSVC
**Project Type**: experiment-pipeline tooling (kind build)
**Performance Goals**: each test under 300 s; the freeze itself is a one-off of about 1-2 h (three full Release builds)
**Constraints**: offline; never in a slot tree; never opens `{main}/out/r6-holdout` or its backup; R6-061 exit classes
only (0, 2, 3, 5); no machine-specific absolute path in committed files; no build-input change in this feature
**Scale/Scope**: 3 configurations, 97 ledger predecessors plus 4 later preconditions, 2 subcommands, 3 tests

## Constitution Check

- I toolchain: native Windows MSVC + CMake presets; stdlib Python only in scripts/experiments (owner rule 2026-12-05).
  No Debug build, no new preset, no compiler pin. PASS
- II offline, deterministic: git, CMake and local binaries only; zero outbound connections; 0 USD. PASS
- III integrations: none; no provider. PASS
- IV Qt-free core: no src/ or CMake change; core-release is built from the existing `windows-msvc-core` preset and
  must report `qt: false`. PASS
- V test-first: each test is written failing first (planted defects), then the commands. PASS
- VI honest evidence: binary sha256 informational only; refusals named; no silent pass when history is missing. PASS
- VII provenance/privacy: record holds commits, versions, flags, hashes and relative paths only; no credentials; MIT
  unchanged; no attribution. PASS

Post-design re-check: unchanged, PASS.

## Design (contracts/evidence-build-cli.md, data-model.md)

1. **Preconditions** (`build-freeze` step 1, also `build-freeze --check-only`):
   - main checkout `{main}` = parent of `git rev-parse --git-common-dir`; freeze commit = `--commit REV` (default
     `main`), resolved to a full sha; it must be an ancestor of `main` (or equal) and `git status --porcelain` of the
     calling checkout is ignored (the build uses a fresh detached worktree, so local edits cannot leak in).
   - ledger `.autonomy/ledger.json` read at the freeze commit (`git show <commit>:.autonomy/ledger.json`), MG-769
     `predecessors` (full list) plus the ids of evidence-build-preconditions.json: each must exist, have state `pass`
     (or `not_applicable` without a source revision) and a `source_revision` that `git merge-base --is-ancestor` puts
     under the freeze commit. Every open id is listed; outcome `refused_preconditions`.
   - parser-inputs.json (MG-744): for both `prompt_key_parser_fix` and `prompt_tempo_parser_fix` the decision is in
     {merged, excluded} (merged: merge commit present and an ancestor of the freeze commit; excluded: commit_checked
     present), as the ledger acceptance allows; at writing both are `merged`. Otherwise outcome
     `refused_parser_inputs` naming the branch.
   - `out/r6-evidence/<commit>/` must not already hold a record-complete freeze (outcome `already_frozen`), unless
     `--rebuild` (same commit, for the same-compiler rebuild check).
2. **Build** (per configuration, in order release, core-release, fp-fast-probe):
   - `git worktree add --detach {main}/out/r6-evidence/<commit>/src <commit>` (once).
   - configure: `cmake --preset windows-msvc -B trees/<cfg>` (release, fp-fast-probe) or
     `cmake --preset windows-msvc-core -B trees/core-release`, run from the worktree, with CXXFLAGS removed from the
     environment, except fp-fast-probe, configured in a fresh directory with `CXXFLAGS=/fp:fast`.
   - build: `cmd /c "start /belownormal /wait /b cmake --build trees/<cfg> --config Release -j 8 --target <clis> &
     call exit %^errorlevel%"`.
   - copy `trees/<cfg>/Release/` (binaries plus the deployed Qt runtime) to `out/r6-evidence/<commit>/<cfg>/`.
   - each step's stdout and stderr go to `logs/<cfg>-<step>.log`; a failed step ends the freeze with outcome
     `build_failed` naming the configuration and step; no record is written.
   - CLIs: release and fp-fast-probe `midigenesis`, `midigenesis_ws`, `midigenesis_ws_mcp`,
     `midigenesis_studio_core`; core-release `midigenesis`, `midigenesis_studio_core`.
3. **Record**: per configuration run every CLI's `--version --json` (all CLIs of one configuration must agree on
   sourceCommit, buildType, fpMode, qt, compiler, engineVersion, else outcome `build_inconsistent`); read
   `CMAKE_CXX_FLAGS` and `CMAKE_CXX_FLAGS_RELEASE` from `trees/<cfg>/CMakeCache.txt` as `compile_flags`; sha256 of
   each binary (informational); sourceCommit must equal the freeze commit (no `-dirty`). Top level: fixture-set
   manifest sha256 and set hash (tests/fixtures/r6/manifest.json at the freeze commit), sha256 of
   tests/fixtures/r6/holdout/sealed.sha256 at the freeze commit (the hash file only), parser decisions copied, checked
   ids with their revisions, `supersedes` (previous record's source_commit or null). The record is written to the
   calling checkout (to be committed by the feature agent); the worktree `src/` is removed afterwards
   (`git worktree remove`), trees and binaries stay.
4. **Checks** (`build-check`, exit 0 with `outcome` in the JSON summary; the CTest pass regex matches `: OK`):
   - `record`: no record → `pre_freeze` (OK). Record → schema and every field present (data-model.md); source_commit
     resolvable (else `history_missing`); `git log --format=%H --name-only <source_commit>..HEAD` filtered to build
     inputs (`src/`, `include/`, `cmake/`, `CMakePresets.json`, any `CMakeLists.txt` whose path does not start with
     `tests/`) → `build_input_after_freeze` naming commit and path; else OK.
   - `after-products`: no record → `pre_freeze`. Record → ledger MG-769 predecessors (full list) plus precondition ids,
     each passed with a source_revision ancestor of source_commit (`predecessor_open` naming every id); the record's
     `checked` list equals that set.
   - `configurations`: no record → `pre_freeze` for the live part. Record → three configurations, every field; fp
     split (fp-fast-probe compile_flags contain `/fp:fast` and fp_mode `fast`; the other two neither and `precise`);
     qt split (release and fp-fast-probe true, core-release false); one compiler string across all three; bin folder
     `out/r6-evidence/<source_commit>/<cfg>`; top-level `source_worktree` equal to `out/r6-evidence/<source_commit>/src`
     and each `build_tree` equal to `out/r6-evidence/<source_commit>/trees/<cfg>` (`built_outside_bin_root` otherwise,
     which is how a slot build is detected).
   - Each test first runs planted self-tests (always), then the live check on the repository.
5. **Runner integration** (configurations test): a planted bin-root holding a copy of the slot's `midigenesis.exe`
   and `midigenesis_studio_core.exe` and a planted record built from their own `--version --json`: accepted by
   `run_experiment.check_evidence_build` although the recorded sha256 differ; the same record with another
   source_commit is refused with a reason starting `wrong_build`.

## Test mapping

| Acceptance item (ledger) | Test | Evidence |
|---|---|---|
| record lists every field for three configurations | governance.r6_evidence_build_configurations | evidence-build-check.json |
| freeze commit descends from every predecessor's merge, full list | governance.r6_evidence_build_after_products | same |
| later preconditions MG-890, MG-891, MG-894, MG-895 passed and ancestors | governance.r6_evidence_build_after_products | same |
| built from a detached worktree at the freeze commit, never in a slot | governance.r6_evidence_build_configurations (source_worktree, build_tree) | same, freeze logs |
| prompt_key_parser_fix merged or excluded | governance.r6_evidence_build_configurations (parser_inputs) | same |
| planted manifest from another commit refused as not_run: wrong_build | governance.r6_evidence_build_configurations (runner) | same |
| same-version rebuild with different sha256 accepted | governance.r6_evidence_build_configurations (runner) | same |
| fp-fast-probe /fp:fast, other two not | governance.r6_evidence_build_configurations | same |
| build-input change after the freeze without newer record fails | governance.r6_evidence_build_record | same |

## Files

- scripts/experiments/evidence.py: `build-freeze` and `build-check` subcommands (one section, docstring lines added).
- scripts/experiments/README.md: two usage lines.
- docs/lab/engineering/rounds/round6/evidence-build-preconditions.json: MG-890, MG-891, MG-894, MG-895 with one-line
  reasons and the amendment source.
- docs/lab/engineering/rounds/round6/evidence-build.json: written by the freeze (implement).
- tests/r6/evidence_build/test_evidence_build_record.py, test_evidence_build_after_products.py,
  test_evidence_build_configurations.py, planted.py (shared planted-repository builder).
- tests/r6/experiments.cmake: three registrations (tests/ CMake file, not a build input).

## Data and fixtures

Planted git repositories, ledgers and records created by the tests in `${CMAKE_BINARY_DIR}/r6_evidence_build/`; the
slot's Release CLIs for the runner check (never of record). The real inputs at freeze time: the ledger, parser-inputs
.json, tests/fixtures/r6/manifest.json and tests/fixtures/r6/holdout/sealed.sha256 at the freeze commit.

## Assumptions

- A1 (reversible) Python, not a C++ `mg_repo_check` subcommand: the R6-230 plan prompt places the freeze in the
  experiment pipeline (scripts/experiments/evidence.py), the owner's rule allows Python there, and a C++ check would
  touch tools/repo_check and its CMakeLists.txt, a build input, so the feature's commits would no longer leave the
  freeze commit untouched. Precedent: MG-776 (tests/r6/holdout). A later port goes through an MG-866-style feature.
- A2 (reversible) The later preconditions live in evidence-build-preconditions.json; the freeze and the
  after-products check read it; tasks.md also holds an unticked freeze task naming MG-890, MG-891, MG-894, MG-895.
- A3 The freeze record's freeze commit is the field `source_commit` (the name the runner, corpus.py holdout and
  evidence.py already read); no second field.
- A4 Bin-root and bin folders are recorded relative to the main checkout (`out/r6-evidence/<commit>`); the runner is
  given the absolute path on the command line.
- A5 Build inputs exactly as the ledger acceptance lists them; tools/ and tests/ (including tests/**/CMakeLists.txt
  and *.cmake under tests/) are not build inputs of the evidence binaries.
- A6 Before the freeze the three checks pass with `pre_freeze` on the live part (spec D2); after the freeze a
  build-input merge fails `governance.r6_evidence_build_record` until a new freeze is recorded.
- A7 The freeze runs through the machine-wide build token (`cmake -P cmake/build_token.cmake -- ...`) like any agent
  build, below-normal, `-j 8`; it is not a gate. No sccache: the VS `windows-msvc` presets do not use it, and evidence
  binaries are compiled from scratch.
- A8 `not_applicable` predecessors are accepted without an ancestry check and listed with `revision: null`.
- A9 Duration is plan-level: about 1-2 h for three cold Release builds; the steps run in the foreground with a bound
  (CTest `--timeout 900` does not apply; each build step has a 3 h limit and a stop is reported as `build_failed`).
- A10 Logs: one log per configuration and step under `out/r6-evidence/<commit>/logs/`; their sha256 go into the
  evidence file, not the record.

## Known issues

- Implement waits until slot-3 finishes MG-763, MG-767 and MG-768, and the freeze itself waits until every predecessor
  plus MG-890, MG-891, MG-894 and MG-895 have passed; MG-890 still needs an owner-approved seam deviation.
- MG-890, MG-891, MG-894 and MG-895 were not ledger entries on main when this plan was written (2026-12-06 amendment
  Part A not yet merged); the freeze treats a missing id as open.
- After the freeze every build-input merge on main fails `governance.r6_evidence_build_record` until a new freeze is
  recorded (intended); the lead must schedule post-freeze product work accordingly.
- Offline is not tested by a dedicated test: the freeze calls only git, CMake and local binaries, and the build has no
  FetchContent, ExternalProject or file(DOWNLOAD) (checked 2026-12-06), so configure downloads nothing.
- Build trees under out/r6-evidence stay on disk (several GB) until the owner removes them after the round.
