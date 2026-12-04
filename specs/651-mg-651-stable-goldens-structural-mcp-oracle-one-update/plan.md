# Implementation Plan: Stable goldens: structural MCP oracle, one update path, pin classes

**Branch**: `feat/mg-651-stable-goldens` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/651-mg-651-stable-goldens-structural-mcp-oracle-one-update/spec.md`

## Summary

Make golden maintenance cheap without weakening determinism (RP-170 P1-P5, `docs/lab/eng-support/golden-churn.md`):

- **P1 structural MCP oracle**: `tests/cmake/mcp_stdio_test.cmake` keeps every protocol-shape check and gains a
  structural golden mode: `tools/list` replies are stored with `"@TOOLS@"` in place of the tool array and compared as JSON
  values, and the tool array is compared against one shared catalogue golden `tests/fixtures/mcp/interop/tools.catalog.txt`
  (`<name> <digest>`, sorted, one tool per line). Embedded content hashes are masked as `@MODEL_REF_SHA@` and
  `@SCHEMA_SHA@`, with the values read from the headers at test time. A write mode of the same script produces the
  goldens, so the digest has exactly one implementation.
- **P2 one front end**: `scripts/update_goldens.py` (stdlib, `python -I`) regenerates the classes `mcp`, `regression`,
  `journeys` and `pins` from the built binaries, requires `--reason`, refuses a dirty tree or a stale build (exit 2,
  nothing written) and writes a JSON diff report.
- **P3 pin classes**: `tests/fixtures/pins-manifest.json` lists every file under `tests/` and `include/` with SHA-256
  literals, class `determinism` / `behaviour` / `input`; `update_goldens.py --check-pins` fails on in-place determinism
  changes, unlisted files, count drift and behaviour entries without a property check.
- **P4 re-pin causes**: `scripts/repin_cause_check.py --range A..B` flags fixture-class modifications without a product
  change, a `Re-pin-cause:` line or an added reason entry.
- **P5 no hash cascades**: the MCP goldens mask the header hashes and the composed planner prompt pins in
  `tests/core_standalone/songwriter_guide_check.cpp` pin the composition with the model reference masked, so a
  model-reference text edit changes only `kModelReferenceSha256`.

Scheduled right after the bootstrap; every later build feature that edits files under `tests/` depends on it.

## Technical Context

**Language/Version**: CMake script mode (CMake >= 3.25, presets minimum), Python 3.10+ stdlib (`python -I`), C++20 for one
existing test source (`songwriter_guide_check.cpp`, Qt-free core test)
**Primary Dependencies**: none new (git CLI for the re-pin check and the dirty-tree check)
**Storage**: checked-in text fixtures (JSONL goldens, catalogue text, JSON manifest)
**Testing**: CTest; five new `governance.r6_*` Python tests, existing `mcp.stdio_*`, `core.songwriter_guide*`,
the five determinism tests
**Target Platform**: Windows x64 (MSVC presets); scripts are platform-neutral
**Project Type**: test infrastructure of a native desktop application
**Performance Goals**: each new governance test < 60 s; structural MCP compare adds < 10 s per session
**Constraints**: offline, no `src/` change, mg_core stays Qt-free, determinism fixtures byte-identical
**Scale/Scope**: 76 tools, 4 MCP session goldens, ~40 files with SHA-256 literals (405 literals)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: CMake script mode and stdlib Python only; no new toolchain. |
| II Offline deterministic core | Pass: no product change; determinism tests and fixtures stay byte-exact (FR-013). |
| III Modular engines | Pass: no module edges change; no `src/` file is touched. |
| IV Verified MIDI | Pass: MIDI pins untouched (`library_v*.txt`, corpus, oracle). |
| V Test-first evidence | Pass: each new check has a planted negative self-test written first; evidence under `.autonomy/evidence/MG-651/`. |
| VI Honest claims | Pass: no quality claim; the report states measured line and hash counts. |
| VII Provenance/privacy | Pass: no credentials; the report contains paths, hashes and the reason only. |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/651-mg-651-stable-goldens-structural-mcp-oracle-one-update/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── structural-golden.md
│   ├── update-goldens-cli.md
│   ├── pins-manifest.md
│   └── repin-cause-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/cmake/mcp_stdio_test.cmake          # structural mode + write mode (TOOLS_CATALOG, HEADER_DIR, WRITE_EXPECTED, WRITE_TOOLS)
tests/fixtures/mcp/interop/               # converted *.expected.jsonl + tools.catalog.txt
tests/fixtures/pins-manifest.json         # deliverable (P3)
tests/core_standalone/songwriter_guide_check.cpp   # composed pins over masked model reference (P5)
tests/scripts/mcp_refresh_goldens.py      # thin shim -> scripts/update_goldens.py --class mcp
tests/r6/goldens/                         # planted registry, fake stdio server, five governance tests, CMake include block
  goldens_tests.cmake                     # the single include block that registers governance.r6_* (FR-015)
  fake_mcp_server.py, planted_registry.json, planted_header/ (generated at test time)
  test_mcp_interop_structural.py, test_update_goldens.py, test_pin_manifest.py,
  test_repin_cause.py, test_model_ref_single_source.py
scripts/update_goldens.py                 # front end (P2) + --check-pins (P3)
scripts/repin_cause_check.py              # P4
tests/CMakeLists.txt                      # one include() line + mcp.stdio_* args (TOOLS_CATALOG, HEADER_DIR)
```

**Structure Decision**: all new tests live in `tests/r6/goldens/` and are registered by one `include()` of
`tests/r6/goldens/goldens_tests.cmake` so the per-area split (R6-250) can move the line as one block.

## Design

### P1 structural MCP golden (contract: contracts/structural-golden.md)

- Inputs: `EXE`, `INPUT`, optional `SERVER_ARGS`, `VERSION`, `EXPECTED`, `EXPECT_LINES`, `MIN_STDERR_LINES`,
  `MAKE_OVERSIZED`, new `TOOLS_CATALOG`, `HEADER_DIR`, `WRITE_EXPECTED`, `WRITE_TOOLS`.
- Masking per actual stdout line: `"version":"<VERSION>"` -> `"version":"@VERSION@"`; when `HEADER_DIR` is set the
  values of `kModelReferenceSha256` (`midigenesis/mgl/examples.h`) and `kMglSchemaSha256` (`midigenesis/mgl/schema.h`)
  are read with `file(STRINGS ... REGEX)` and replaced by `@MODEL_REF_SHA@` / `@SCHEMA_SHA@`. A missing constant in a
  given header is a fatal error.
- A line whose `result.tools` is an array is a tools line: for each element `string(JSON GET)` the object, remove all
  whitespace, `string(SHA256)` -> digest; collect `<name> <digest>`, sort. The line itself is normalised with
  `string(JSON SET ... result tools "\"@TOOLS@\"")` and compared with the expected line by `string(JSON EQUAL)`.
  Every other line is compared byte-exact after masking (FR-004).
- Catalogue: every tools line's sorted list must equal `TOOLS_CATALOG` line for line; a difference reports added,
  removed and changed tool names.
- Write mode (`WRITE_EXPECTED`): runs the same shape checks, then writes the masked lines; for a tools line the raw
  masked text with the array replaced by `"@TOOLS@"` (substring from `"tools":[` to the closing `]` when the array is the
  last member, verified by `JSON EQUAL` against the SET form, otherwise the whitespace-free SET form). `WRITE_TOOLS`
  receives the catalogue.
- Digest whitespace removal makes the digest independent of the JSON writer's layout across CMake versions; the cost
  is that whitespace-only edits inside one tool's strings are not detected (spec Edge Cases).

### P2 front end (contract: contracts/update-goldens-cli.md)

- `python -I scripts/update_goldens.py [--class C[,C..]] --reason TEXT [--build-dir DIR] [--config Release]
  [--report PATH] [--root DIR] [--mcp-server "exe|arg|..."] [--cmake PATH]`; default classes: all.
- Refusals (exit 2, nothing written): missing/empty reason; unknown class; `git status --porcelain` non-empty under
  `--root`; a needed binary missing or older than the newest tracked file in its input set
  (`midigenesis_mcp`: `src/**`, `include/**`, every `CMakeLists.txt`; `mg_core_tests`: those plus `tests/**/*.cpp|h`).
  `--mcp-server` replaces the server binary for planted tests; its staleness is checked against the same input set
  using the given exe's mtime.
- Classes: `mcp` runs the CMake script in write mode per session (legacy, modern, resources, noise with oversized
  message) into a temp dir, checks the two catalogues are identical and copies changed files; `regression` runs
  `regression_tool check` and only on failure `regression_tool repin <root> --out-dir tests/fixtures/regression
  --reason TEXT` (new version, never overwrite); `journeys` runs `round5_journeys_check tests/fixtures/round5_journeys
  --write-oracles tests/fixtures/round5_journeys/oracles`; `pins` regenerates the manifest (keeps classes, applies the
  manifest's path rules to new files, refuses with exit 1 when a determinism value disappeared).
- Report (FR-008): `{schema:"mg.goldens.report/1", reason, revision, dirty:false, classes, files:[{path, old_sha256,
  new_sha256, changed_lines, tools_added, tools_removed, tools_changed}], changed_files, exit}` written to `--report`
  (default `out/goldens-report.json`) on exit 0 only.

### P3 pin manifest (contract: contracts/pins-manifest.md)

- `{schema:"mg.pins.manifest/1", hash_pattern:"[0-9a-f]{64}", roots:["tests","include"], rules:[{glob, class,
  property_check?, why}], files:[{path, class, count, values? , property_check?, why}]}`.
- `--check-pins` scans tracked files (git ls-files, or a walk for a planted non-git root) for the pattern with
  hex-boundary guards, then: unlisted file -> fail; listed file missing -> fail; count of a determinism or input entry differs -> fail (behaviour counts are informational: the tool
  catalogue and examples.h change by design); determinism
  value missing -> fail ("in-place change"); behaviour without `property_check.test` or with a test name that does not
  occur in any `tests/**/CMakeLists.txt` / `tests/**/*.cmake` -> fail.
- Determinism files: `tests/fixtures/regression/library_v*.txt`, `tests/fixtures/mgl/corpus/corpus.json`,
  `tests/fixtures/mgl/compile/oracle.json`, `tests/fixtures/round5/pre-repair/pre_repair.json`, plus the source pins
  that guard byte-exact output of fixed inputs where applicable (decided per file at implementation, recorded with `why`).

### P4 re-pin cause check (contract: contracts/repin-cause-cli.md)

- `python -I scripts/repin_cause_check.py --range A..B [--repo DIR] [--json]`; exit 0 clean, 1 violations, 2 usage.
- Non-merge commits only; `git diff-tree -r --name-status --no-renames` (status M = re-pin candidate).
- Fixture class per FR-012; strict hex test-source check strips 16+ hex runs from changed non-comment lines and compares
  the removed and added multisets.
- Causes: product path in the same commit; message line `^Re-pin-cause:\s*(MG-\d+|RP-\d+|[0-9a-f]{7,40})\s*$`;
  an added diff line in that fixture holding a reason entry: a `"reason":` key or a line starting with `reason:` or
  `reason=` (optionally after `#` or `//`); prose that merely contains the word does not count.

### P5 single source

- Goldens use the tokens (P1). `songwriter_guide_check.cpp`: `kComposedPins` pin `sha256(composed with
  mgl::modelReference() replaced by "@MODEL_REFERENCE@")`; the existing composition-order check keeps proving the full
  reference is embedded. Previous full-text pins move to the comment block.
- `governance.r6_model_ref_single_source`: literal values of both constants occur in exactly one tracked file under
  `tests/`, `include/`, `src/`; the goldens carry the tokens; `songwriter_guide_check.cpp` masks; planted header edit
  counts exactly 1 file to change; a planted copying fixture fails with its name.

## Data and fixtures

The current MCP interop goldens (converted once by the front end), the regression library, the corpus pins and the
exact.mgl oracle (unchanged); planted registry `tests/r6/goldens/planted_registry.json` (3 tools), fake stdio server
`tests/r6/goldens/fake_mcp_server.py` and planted commits built at test time in a temporary git repository.

## Deliverables and evidence

- `tests/fixtures/pins-manifest.json`.
- `.autonomy/evidence/MG-651/goldens-report.json` (the front end's report of the MCP conversion plus determinism fixture
  SHA-256 before/after), `.autonomy/evidence/MG-651/README.md` with commands, exit codes, log sha256 and revision.

## Tests

| Test | Kind | Guards |
|---|---|---|
| governance.r6_mcp_interop_structural | Python + CMake script, planted server | US1 1-4, FR-001..FR-004 |
| governance.r6_update_goldens_report | Python, planted repo/build | US3 1-5, FR-006..FR-008 |
| governance.r6_pin_manifest | Python, real tree + planted copies | US4 1-5, FR-009, FR-010 |
| governance.r6_repin_cause | Python, planted git repo | US5 1-5, FR-011, FR-012 |
| governance.r6_model_ref_single_source | Python, real tree + planted copies | US2 1-4, FR-005 |
| cli.mgl_compile_deterministic_midi / _project, cli.mgl_corpus_reproduce, cli.reproduce, core.regression_library | existing | US6, FR-013 |

Existing suites that must stay green: `mcp.stdio_` (US1 5), `core.songwriter_guide` (US2 4).

## Assumptions

- Classes beyond the two in RP-170: `input` covers SHA-256 literals that are test inputs or provenance (seed SQL,
  upstream file hashes, perf baseline metadata) and are not output pins (Recommended over forcing them into
  `behaviour`, which would demand a meaningless property check).
- Stale build means the binary's last build (max of its mtime and MSBuild's `<target>.tlog/<target>.lastbuildstate`,
  which every build of the project stamps even when the binary is up to date) is older than its tracked input set (the VS generator has no cheap dry-run); a merge that
  touches sources therefore requires a rebuild before updating goldens, which is intended.
- The re-pin cause check is not run over history in CTest (the 11 historical cause-less commits would fail and other
  branches' commits are outside this feature); it is exercised by planted commits and offered to the lead as a range
  check; pre-merge wiring belongs to R6-250.
- `Re-pin-cause:` values accepted: an MG id, an RP id or a 7-40 digit commit sha.
- Commits of this feature that convert the MCP goldens carry `Re-pin-cause: MG-651`.
- MG-652 splits `tests/CMakeLists.txt` in parallel; this feature adds one `include()` line and edits the existing
  `mcp.stdio_*` argument lists only.

## Known issues

- Analyze LOW T1: prose says "catalogue", the file is `tools.catalog.txt` (name kept).
- Whitespace-only edits inside a tool's strings do not change its digest (layout independence tradeoff).
- The previous full-text composed prompt hashes cited in `specs/628-.../contracts/ab-protocol.md` stay historical; the
  live pin is over the masked composition.

## Complexity Tracking

No constitution violations.
