# Implementation Plan: Round 6 Python test folders to CTest

**Branch**: `feat/mg-866-752-pytests-client-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/866-mg-866-round-6-python-test-folders-to-ctest-claims-docs/spec.md`

## Summary

Port six Round 6 Python checks (and one development tool) to `mg_repo_check` subcommands, register their unchanged
CTest names in a new batch list `tests/repo_check/batches/mg-866.cmake`, record parity in
`tests/repo_check/parity/mg-866.json` (full lines in `.autonomy/evidence/MG-866/parity.md`) and delete the Python files in
the commit that switches each registration. Checks that need git output or product programs use the batch R6-277 job
protocol (`tests/repo_check/drivers/r6-277-jobs.cmake`). The stored critique subset stays Python with the R6-220 reader
and moves to the allowed `tests/r6/corpus/critique_stored/` folder.

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only), CMake 3.25+ script mode

**Primary Dependencies**: `mg_repo_check` helpers (`repo_check.h`, `helpers/py_json.h`, `checks/r6_277_jobs.h`), mg_core's
Qt-free JSON reader; the SHA-256 of `tests/oracles/fileformat/sha256.cpp` already linked into `mg_repo_check`

**Storage**: repository files only; scratch folders under the CTest build directory

**Testing**: CTest (Release suite), the per-check `--self-test` planted cases run by `governance.r6_repo_check_helpers`
and by each check's own `--all`/self-test mode where the Python check ran its self-test first

**Target Platform**: Windows x64 (MSVC); code stays portable (no Windows API)

**Project Type**: developer tooling (repository checks)

**Performance Goals**: each check finishes within its existing CTest TIMEOUT (60-600 s); claims checks under 10 s

**Constraints**: no process start in `mg_repo_check`; no Python in the six folders; never read `out/r6-holdout`; offline

**Scale/Scope**: about 2 000 lines of Python (check_claims_docs 564, check_holdout_sealed + repo_files + seal 839,
check_fixture_manifest + draw_targets 697, check_style_band_sources 216, check_journey_record_hygiene 162,
derive_known_answers 308, studio_cli_check 242)

## Constitution Check

- Native Windows toolchain, MSVC + CMake presets: PASS (C++20 in the existing `mg_repo_check`, CMake script drivers).
- Qt-free core: PASS (`mg_repo_check` links mg_core only for JSON; no Qt).
- C++ first, Python only in `scripts/experiments/` and allowed test folders: PASS; the one remaining Python test (stored
  critique subset) moves into an allowed experiment-pipeline test folder because it exercises the R6-220 reader.
- Offline default: PASS (no network; mock providers only in the product runs of the studio and journey checks).
- Preserve fixture hashes: PASS (no fixture changes; the redraw must reproduce committed sidecars byte for byte).
- No AI attribution: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/866-mg-866-round-6-python-test-folders-to-ctest-claims-docs/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/subcommands.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── claims_docs.cpp            # claims-docs readme-status|loopback|engines|spec215 (MG-650)
├── style_band_sources.cpp     # style-band-sources (MG-661)
├── holdout_sealed.cpp         # holdout-sealed [--self-test|--all] [--holdout-root] ; seal-holdout (MG-649)
├── holdout_seal.h             # shared hash-file parser, schema validator, main-checkout lookup (used by fixture-manifest)
├── fixture_manifest.cpp       # fixture-manifest [--self-test|--all|--write-manifest|--write-seeds] (MG-659)
├── py_random.h                # Python random.Random (MT19937 init_by_array, getrandbits, randrange, choice)
├── draw_targets.cpp           # draw-targets [--write] (seeded sidecar redraw)
├── journey_hygiene.cpp        # journey-record-hygiene (MG-658; job protocol for mg_core_tests / midigenesis_ws)
├── known_answers.cpp          # known-answers --check|--write FIXTURE (MG-658 development tool)
└── studio_cli.cpp             # studio-cli core|deterministic|parity (MG-662; job protocol)
tests/repo_check/batches/mg-866-{claims,seal,runs}.cmake   # registrations under the unchanged CTest names (one per part)
tests/repo_check/parity/mg-866-{claims,seal,runs}.json     # parity records
tests/r6/corpus/critique_stored/         # stored_subset.py + test_critique_stored_corpus.py (moved, R6-220 reader)
```

Removed: every `.py` in tests/r6/claims_docs, hardening, holdout_sealed, fixture_manifest, style_bands, critique/stored and
tests/cli/studio/core/studio_cli_check.py; tests/r6/claims_docs/claims_docs.cmake (its four registrations move to the batch
list); the Python registrations in tests/governance/CMakeLists.txt and tests/cli/CMakeLists.txt; the seven MG-866 entries
of `checks/no_python_tooling.cpp`.

**Structure Decision**: one source file per ported script in the existing check folder (glob-registered); one batch
list and one parity record, as every earlier porting batch.

## Design

1. **Registrations**: file checks use `mg_add_repo_check` (git file list from `RepoCheckDriver.cmake`); checks that need
   git or product output use a batch-local `_mg_866_jobs_test` that runs `r6-277-jobs.cmake` (same pattern as batch
   R6-291). PASS_REGULAR_EXPRESSION, SKIP_REGULAR_EXPRESSION, LABELS and TIMEOUT copied verbatim from the old lines.
2. **Self-tests**: each check keeps its Python self-test cases. Where the Python CTest ran `--all` (self-test then repository
   mode) the C++ check does the same in one run and prints the same pass line; the same cases are also its `selfTest` hook
   so `governance.r6_repo_check_helpers` covers them.
3. **git reads**: holdout-sealed needs `git ls-files -s` (staged blob ids) and the git-top probe for the planted staged and
   untracked copies; claims-docs evidence mode needs `git rev-parse HEAD` (read from `.git` files without a process). Jobs
   are requested through `r277::Jobs`.
4. **Holdout**: default holdout root `{main checkout}/out/r6-holdout`, main checkout resolved from the `.git` file's
   `gitdir`/`commondir` without a process. Development and parity always pass an explicit `--holdout-root` to an absent or
   planted folder.
5. **Python random**: `py_random.h` reproduces CPython's `random.Random(int)`: `init_by_array` of the 32-bit words of the
   seed, `genrand_uint32`, `getrandbits(k)` (k <= 32), `_randbelow` by rejection, `randrange(a, b)` and `choice`. The
   draw is checked against the committed 24 sidecars.
6. **Journey hygiene**: in-process journeys through `mg_core_tests round5_journeys_check` (job), the process journey
   through the existing harness `tests/scripts/round5_cli_journey.py` (owned by MG-869c, which ports it) when
   `midigenesis_ws` and Python are present, otherwise a printed skip; two runs into separate work folders, byte compare,
   pattern scan (ECMAScript regex equivalents of the three Python patterns).
7. **Studio CLI**: `midigenesis_ws` and `midigenesis_studio_core` runs as jobs with the same arguments and stdin; envelope
   validation against `docs/cli/schema/studio-envelope.schema.json` with the same small validator; transcript and
   parity comparisons as before.
8. **Parity**: for each check a scratch driver runs Python (from the base commit copy) and C++ on the current tree and on
   each planted tree; exit codes, counts and the 16-hex digest of the sorted defect lines go to the JSON record, full lines
   to parity.md. Then the Python files are deleted and registrations switched in one commit per check group.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|-----------|------------|--------------------------------------|
| Stored critique subset stays Python (moved) | It selects only through the R6-220 single reader (scripts/experiments/corpus.py) | A C++ port would be a second reader of recorded LLM data, which R6-220 forbids |
| Journey hygiene still calls the MG-869c Python harness for the process journey | That harness belongs to MG-869c, which ports it | Porting it here would collide with MG-869c's files |
