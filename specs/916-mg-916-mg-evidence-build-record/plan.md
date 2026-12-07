# Implementation Plan: `mg_evidence build freeze/check` and the CLI reference target

**Branch**: `feat/mg-913-916-corpus-runner-build` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/916-mg-916-mg-evidence-build-record/spec.md`

## Summary

Port evidence.py build-check (record, after-products, configurations) and the build-freeze precondition verdict
(`--check-only`) into tools/evidence/build_record.h/.cpp with a `build` command (`build check <which>`, `build freeze
--check-only`). Git facts come from read-only queries (rev-parse, merge-base --is-ancestor, show, log --name-only)
through proc.h. The configurations check reuses MG-915's evidence-build check for the local binaries. The CLI reference
renderer moves into the studio catalog code (src/cli/studio_cli_reference.cpp) and the catalog page generator
(r6_studio_catalog_check) gains a `cli_reference <path> [--write]` mode, wired into the goldens catalogs class. Tests:
`evidence.r7_build_record` (cmake -P on planted git repositories, expectations from evidence.py, live parity when
Python is present, plus the cli.md byte comparison); `governance.r6_evidence_build_record` stays as is.

## Technical Context

**Language/Version**: C++20; Python 3.12 only as the oracle (evidence.py unchanged)
**Primary Dependencies**: mg_evidence_lib (envelope, canonjson, proc.h runGit), MG-915 runner_checks (evidence-build
check), mg_core JSON and regex; mg_studio_cli catalog builder for cli.md
**Storage**: read-only: .autonomy/ledger.json, evidence-build.json, evidence-build-preconditions.json,
parser-inputs.json, the fixture manifest and hash file at the freeze commit (`git show`); cli.md written only in
`--write`
**Testing**: evidence.r7_build_record (tests/evidence/build_record/), governance.r6_evidence_build_record unchanged
**Target Platform**: Windows x64; portable code (git on PATH)
**Project Type**: repository tooling command plus a generator target
**Performance Goals**: a check on this repository under 10 s (one `git log` over the post-freeze range)
**Constraints**: mg_evidence links mg_core only; no build, no clock; never reads out/r6-holdout (the hash file is the
committed tests/fixtures/r6/holdout/sealed.sha256 path, read by `git show` only inside the precondition record path,
which this feature does not write)
**Scale/Scope**: ledgers of ~1000 features; post-freeze histories of hundreds of commits

## Constitution Check

| principle | status |
|---|---|
| I Native toolchain | pass: C++/CMake; Python only as the oracle |
| II Offline, deterministic | pass: read-only git, no network, no clock |
| V Test-first, evidence | pass: planted repositories, every outcome |
| VI Honest claims | pass: history_missing never a pass; nothing here claims a freeze |
| VII Provenance | pass: planted inputs only; never the holdout |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/916-mg-916-mg-evidence-build-record/  plan.md research.md data-model.md quickstart.md contracts/build-cli.md tasks.md equivalence.md
tools/evidence/build_record.h, build_record.cpp     # build input rule, record problems, three checks, preconditions
tools/evidence/build_commands.cpp                   # `build check`, `build freeze --check-only`
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # one registration line, source lines
src/cli/studio_cli_reference.cpp                    # renderCliReference(catalog, envelope fields)
src/cli/studio_core.h                               # one declaration
tests/cli/studio/catalog/catalog_check.cpp          # mode cli_reference <path> [--write]
cmake/goldens_update.cmake                          # catalogs class: cli.md step and written-file line
docs/cli/schema/evidence-build-check.schema.json, evidence-build-freeze.schema.json
tests/evidence/build_record/build_record.cmake      # evidence.r7_build_record
tests/evidence/CMakeLists.txt                       # registration block
```

**Structure Decision**: own files in tools/evidence (G2 edits other pack files); the reference renderer sits beside the
catalog page writer so both come from one catalog.

## Complexity Tracking

None.
