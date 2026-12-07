# Implementation Plan: `mg_evidence bundle write/verify/compare` and `lineage write/query/check` (MG-910)

**Branch**: `feat/mg-910-912-evidence-pack` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/910-mg-910-mg-evidence-bundle/spec.md`

## Summary

Six commands added to G1's `mg_evidence` command table. `bundle write` builds the content and environment parts of
a run folder exactly as evidence.py `bundle` (canonical JSON, JSON lines and text; the volatile split on code points;
floats rounded to 12 significant digits) and writes a stored zip whose bytes equal Python's zipfile output (version
20, UTF-8 name flag, fixed DOS date, Unix attributes, no data descriptor, no extra fields). `bundle verify` reads the
zip through a small stored-zip reader and recomputes every row and both roots. `bundle compare` ports
`compare_bundles` and the compare-mode cleanroom report (JSON and Markdown). `lineage write|query|check` port the
PROV-JSON records, chain walk and hash comparison. Equivalence is tested against a `python -I` oracle that imports
evidence.py, on planted run folders, bundles, table lists and record breaks built by the CMake test.

## Technical Context

**Language/Version**: C++20 (MSVC via the CMake presets; portable standard C++ only); CMake 3.25 script mode for tests
**Primary Dependencies**: G1's mg_evidence_lib (cli, canonjson, files, experiments helpers), mg_core (`mg::Json`,
sha256, `mg::platform::getEnv`); no new library (zip and CRC-32 written here, stored entries only)
**Storage**: files named on the command line and their default locations only
**Testing**: CTest `evidence.r7_bundle`, `evidence.r7_lineage` (cmake -P scripts; oracle.py beside each)
**Target Platform**: Windows x64 primary; portable code (Linux L1-L4 builds it unchanged)
**Project Type**: repository tooling CLI
**Performance Goals**: a 100-file dev run folder bundles in under 2 s
**Constraints**: no Qt, no network, no process start (FR-010); deterministic bytes; zip64 refused (exit 3)
**Scale/Scope**: about 900 lines C++, 300 lines CMake tests, 120 lines oracle, 6 schema files

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++20, CMake presets; Python only as the test oracle of the code it replaces |
| II Offline, deterministic | pass: no network, no clock in content; fixed zip date; host is an environment field |
| III Modular, safe integrations | pass: pack files in tools/evidence on G1's library; links nothing new |
| IV Verified MIDI correctness | n/a: MIDI files are bundled as raw bytes |
| V Test-first, evidence | pass: two named CTests, planted inputs, byte comparison with the oracle |
| VI Honest quality | pass: declared differences (host, python) listed; zip64 limit stated |
| VII Provenance, license | pass: MIT unchanged; no copied code (zip layout from the format, CRC-32 table computed) |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/910-mg-910-mg-evidence-bundle/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/bundle-lineage-cli.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/
├── zipstore.h / zipstore.cpp       # CRC-32, stored-zip writer (Python zipfile layout) and reader
├── bundle.h / bundle.cpp           # volatile split, canonical forms, bundle write, verify, compare, report Markdown
├── bundle_commands.cpp             # bundle write|verify|compare command table entries
├── lineage.h / lineage.cpp         # run facts, PROV records, structure, chain, hashes, query
├── lineage_commands.cpp            # lineage write|query|check
├── commands.h / commands.cpp       # + bundleCommands(), lineageCommands() (one line each)
├── canonjson.h / canonjson.cpp     # + Form::PrettyUnicode (indent 2, ensure_ascii=False), shared with MG-912 T004
└── CMakeLists.txt                  # + the new sources
docs/cli/schema/
├── evidence-bundle-write.schema.json, evidence-bundle-verify.schema.json, evidence-bundle-compare.schema.json
└── evidence-lineage-write.schema.json, evidence-lineage-check.schema.json, evidence-lineage-query.schema.json
tests/evidence/
├── CMakeLists.txt                  # + evidence.r7_bundle, evidence.r7_lineage
├── bundle/bundle.cmake, bundle/oracle.py
└── lineage/lineage.cmake, lineage/oracle.py
```

**Structure Decision**: pack files sit beside G1's core files in the same library; the two shared G1 files touched
(commands.*, canonjson.*, CMakeLists.txt) get additive lines only. Planting is done in the CMake scripts (file(WRITE)
and copies); the oracle only calls evidence.py functions and prints canonical JSON.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Own stored-zip writer/reader | byte-identical zip with Python's layout; no zip library in mg_core | a third-party zip library adds a dependency and writes different headers |
| Additive Form in G1's canonjson | lineage records and the compare report use `ensure_ascii=False` with indent 2 | a second writer would duplicate the float repr and escaping rules |
