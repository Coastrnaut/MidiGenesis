# Implementation Plan: theory fixtures version 2 relabelling (MG-925)

**Branch**: `feat/mg-924-926-theory-fixtures` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Port validity.py `build_v2` (relabelled, v2_label, apply_a1, not_applicable, family, block_lines, NEW_PASSAGES,
new_passage and the version 2 manifest; scripts/experiments/validity.py lines 2055-2390) into the same Qt-free mg_core
module as MG-924 and expose it as `studio theory fixtures generate --version 2 --split dev --root REPO --out DIR`. The
proof is mechanical: all 317 files equal tests/r6/theory/fixtures-v2 byte for byte.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); reference Python 3 validity.py.

**Primary Dependencies**: mg_core only: `mg::Json` (parse; canonical dump compact and indent 1), `sha256Hex`, the
MG-924 helpers in the same translation unit (chord, docJson, findingJson, NAMES, RULES).

**Storage**: input bytes read by the handler from `REPO/tests/r6/theory/fixtures/dev/*`,
`REPO/docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md` and the two amendment files; output under
`DIR/fixtures-v2/`.

**Testing**: `mg_core_tests` program `r7_theory_fixtures_v2_check` (CTest core.r7_theory_fixtures_v2: 317-file byte
identity, planted label change, repeatability); cases added to cli.r7_theory_fixtures_generate (version 2 through
both hosts, `--split test` and `--definitions` refusals, missing input exit 3).

**Target Platform**: Windows x64; portable C++.

**Project Type**: library function + option on the existing command row.

**Performance Goals**: under 5 s (316 small files).

**Constraints**: byte identity; Json values share nested storage on copy, so every changed label is built from a
fresh parse; no product checker (I1); no clock, host or absolute path; no draws (version 2 is deterministic).

**Scale/Scope**: ~450 lines of C++, one test program, CLI cases.

## Constitution Check

- I. Native Windows toolchain: no new dependency. PASS
- II. Local-first, offline, deterministic core: bytes in, bytes out; no file system in the generator. PASS
- III. Modular engines: same module as MG-924; no checker include. PASS
- IV. Verified MIDI correctness: version 2 has no SMF (labels name `smf: null`). PASS
- V. Test-first: the byte-identity test is the acceptance; equivalence log in the spec folder. PASS
- VI. Honest quality: no new claim. PASS
- VII. Provenance: constructed passages only. PASS

## Project Structure

```text
include/midigenesis/theory/fixtures.h   # + V2Inputs, generateV2, the fixed repository paths
src/theory/fixtures_v1.cpp              # + version 2 section (same translation unit: shares the MG-924 helpers)
src/cli/studio_theory_fixtures.cpp      # + --version, --root; reads the inputs; writes DIR/fixtures-v2/
tests/r7/theory_fixtures/r7_theory_fixtures_v2_check.cpp, core_tests.cmake, theory_fixtures_cli.cmake
```

**Structure Decision**: version 2 lives beside version 1 in one translation unit, mirroring validity.py, so the
helpers (chord, finding, note list JSON) are shared instead of duplicated.

## Complexity Tracking

None.
