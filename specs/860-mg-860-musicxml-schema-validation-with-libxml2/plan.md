# Implementation Plan: MusicXML schema validation with libxml2

**Branch**: `feat/mg-860-musicxml-libxml2` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/860-mg-860-musicxml-schema-validation-with-libxml2/spec.md`

## Summary

Replace `scripts/validate_musicxml.ps1` (MSXML 6 and .NET engines) with `mg_musicxml_xsd`, a small standard C++20
program under `tools/musicxml_xsd/` that validates MusicXML files against the vendored MusicXML 4.0 schema with
libxml2's XML Schema engine. libxml2 is found with `find_package(LibXml2)` only; when it is absent (or is a MinGW build
the MSVC toolchain cannot link) the program is not built and the two schema tests are registered with
`-DSKIP_REASON=<reason>`, so their CMake drivers print `SKIPPED: <reason>` and exit 77, which CTest reports as skipped
through `SKIP_RETURN_CODE 77`. A new guard `governance.r6_musicxml_xsd_skip_reason` (a `cmake -P` driver) proves the
skip path is a skip and never a pass, reads the registered properties through `ctest --show-only=json-v1`, scans the new
files for non-portable constructs, and (when the validator exists) checks it on committed planted fixtures. The old
script and the `export.musicxml_xsd_dotnet` test are deleted in the switching commit; parity is recorded in
`.autonomy/evidence/MG-860/parity.md`. No product (src/) change.

## Technical Context

**Language/Version**: C++20 (MSVC 19.51), CMake 4.4 scripts (`cmake -P`); minimum CMake for `cmake_language(EXIT)` is 3.29
(the drivers fail loudly, never pass, on an older CMake).

**Primary Dependencies**: libxml2 (MIT), development/test-time only, through `find_package(LibXml2)` (CMake's
FindLibXml2 module, imported target `LibXml2::LibXml2`); never downloaded, never installed, never shipped.

**Storage**: files only (scratch under the test binary directory).

**Testing**: CTest: `export.musicxml_xsd` (tests/cli/CMakeLists.txt), `mcp.export_musicxml_xsd`
(tests/mcp/CMakeLists.txt), `governance.r6_musicxml_xsd_skip_reason` (registered in tests/cli/CMakeLists.txt next to
the schema test it guards; a pointer comment in tests/governance/CMakeLists.txt).

**Target Platform**: Windows x64 MSVC (portable source; nothing Windows-specific).

**Project Type**: development tool + CTest drivers.

**Performance Goals**: the schema tests stay within their current time (about 3.4 s for `export.musicxml_xsd`); guard
under 30 s; TIMEOUT 300 on each.

**Constraints**: Qt-free, not linked into mg_core or Qt targets; offline (no network: schema imports mapped to local
files, other remote references refused, document DTD not loaded, `XML_PARSE_NONET`); no `powershell`, `cmd`, COM,
.NET, `windows.h` in new code or its CMake.

**Scale/Scope**: 5 CLI exports + >= 4 MCP exports + 4 committed fixtures per run.

## Design

### Validator `mg_musicxml_xsd` (tools/musicxml_xsd/musicxml_xsd.cpp)

- Usage: `mg_musicxml_xsd --xsd <dir> <file>...`; the directory holds `musicxml.xsd`, `xml.xsd`, `xlink.xsd`.
- Exit codes: 0 all valid; 1 at least one file invalid or unreadable, or schema unusable; 2 usage error (no `--xsd`, no
  files, unknown option). Contract: [contracts/validator-cli.md](contracts/validator-cli.md).
- External resource loader (`xmlSetExternalEntityLoader`): the URLs `http://www.musicxml.org/xsd/xml.xsd` and
  `http://www.musicxml.org/xsd/xlink.xsd` map to the files in `--xsd`; any other URL with a scheme (`http:`, `https:`,
  `ftp:`) is refused (an error line `refused external resource <url>`, nothing fetched); local paths use the default
  loader. libxml2 deprecation warnings (C4996) are disabled for this target in CMake, not in the source.
- Documents are parsed with `XML_PARSE_NONET` (no `XML_PARSE_DTDLOAD`, no `XML_PARSE_NOENT`), so the MusicXML DOCTYPE's
  remote DTD is never loaded (MSXML parity: `resolveExternals=false`).
- Errors are collected with the structured error handlers (parser and schema validator); a file's verdict line is
  `INVALID <file> line <N>: <message>` for the first error plus ` (+K more)`; libxml2 schema messages name the element
  (`Element 'not-a-musicxml-element': This element is not expected. ...`).
- The structured error callback signature differs before libxml2 2.12 (`xmlErrorPtr`) and from 2.12 (`const xmlError *`);
  handled with `LIBXML_VERSION`.

### CMake (tools/musicxml_xsd/CMakeLists.txt, added from tools/CMakeLists.txt)

- `find_package(LibXml2 QUIET)`. Usable when found and, under MSVC, the library is not a MinGW `.a`/`.dll.a`.
- Usable: `add_executable(mg_musicxml_xsd ...)`, link `LibXml2::LibXml2`, `mg_apply_flags`, MSVC `/wd4996`; if a
  `libxml2*.dll` sits in `<libdir>/../bin`, a POST_BUILD `cmake -E copy_if_different` puts it next to the program.
- Not usable: no target; global property `MG_MUSICXML_XSD_SKIP_REASON` holds the reason, e.g. `libxml2 not found by
  find_package(LibXml2) at configure time (test-time dependency, never downloaded; install it and add it to
  CMAKE_PREFIX_PATH to run the MusicXML schema validation)`.

### Drivers (tests/cmake/musicxml_xsd_test.cmake, tests/cmake/mcp_musicxml_xsd_test.cmake)

- First statement block: if `SKIP_REASON` is defined, print `musicxml_xsd: SKIPPED: <reason>` (resp. `mcp_musicxml_xsd:
  SKIPPED: ...`) and `cmake_language(EXIT 77)`. No pass line is ever printed on this path.
- Otherwise same export steps as today; validation runs `${VALIDATOR} --xsd <dir> <files...>`; negative control as
  today (derived from the first export) plus the committed planted fixture
  `tests/fixtures/musicxml/invalid/unknown_element.musicxml`; each rejection must name `not-a-musicxml-element`.
- `-DSCRIPT`/`-DENGINE` inputs are removed.

### Guard (tests/cmake/musicxml_xsd_skip_reason_check.cmake) = `governance.r6_musicxml_xsd_skip_reason`

Inputs: `-DCLI_DRIVER -DMCP_DRIVER -DCTEST -DBUILD_DIR -DCONFIG -DSRC -DWORK -DXSD -DFIXTURES` and either `-DVALIDATOR`
or `-DSKIP_REASON`. Checks, each with a planted negative that the same check function must reject:

1. Skip path: run each driver with `-DSKIP_REASON=planted-skip-reason`; require exit 77, `SKIPPED: planted-skip-reason`,
   no `: OK`. Negative: a planted driver in WORK that prints the pass line and exits 0 is rejected.
2. Properties: `ctest --test-dir BUILD_DIR -C CONFIG -N --show-only=json-v1 -R "^(export\.musicxml_xsd|mcp\.export_musicxml_xsd)$"`,
   parsed with `string(JSON)`: both tests exist, `SKIP_RETURN_CODE` = 77 and `PASS_REGULAR_EXPRESSION` set. Negative:
   a planted JSON without `SKIP_RETURN_CODE` is rejected. The same listing without `-R` must not contain `export.musicxml_xsd_dotnet` (retired).
3. Portability scan of `tools/musicxml_xsd/*`, both drivers, and that `scripts/validate_musicxml.ps1` is absent.
   Forbidden tokens are assembled from pieces so the guard does not match itself. Negative: a planted driver line with
   the PowerShell call is flagged.
   License records: `docs/licenses/dependencies.json` (read with `string(JSON)`) has a `build_tools` entry named
   `libxml2` with license `MIT` and a scope saying not shipped, and no `runtime` entry for it; `THIRD_PARTY_NOTICES.md`
   names libxml2 as not shipped (US3 scenario 3).
4. Validator (only when `VALIDATOR` is given): planted invalid fixture -> exit 1 and element named; wrong-root fixture ->
   exit 1 `INVALID`; malformed fixture -> exit 1 `INVALID`; remote-entity fixture -> exit 1, `INVALID`, no fetch; valid
   minimal fixture -> exit 0 `VALID`; no files -> exit 2. When absent: prints `validator checks: not applicable
   (SKIPPED: <reason>)`.
5. Prints `r6_musicxml_xsd_skip_reason: OK` (PASS_REGULAR_EXPRESSION).

### Fixtures (tests/fixtures/musicxml/)

`valid/minimal.musicxml` (hand-written one-note score), `invalid/unknown_element.musicxml` (the planted file: one
`<not-a-musicxml-element/>` before `<divisions>`), `invalid/wrong_root.musicxml`, `invalid/malformed.musicxml`,
`invalid/remote_entity.musicxml` (internal-subset external entity with an `http://example.invalid/` system id).
All original, no copied music.

### Docs and licenses

- `docs/licenses/dependencies.json`: `build_tools` entry for libxml2 (license MIT, source
  https://gitlab.gnome.org/GNOME/libxml2, scope `development (test-time MusicXML schema validation only); not shipped,
  never downloaded`, verified `not installed on the recording host`).
- `docs/licenses/THIRD_PARTY_NOTICES.md`: a "Development and test-time dependencies (not shipped)" paragraph naming
  libxml2, MIT, upstream source, and that no libxml2 file is in the package.
- `tests/fixtures/musicxml/xsd-4.0/SOURCE.md`: usage line switches to `mg_musicxml_xsd` (libxml2).
- `docs/mcp/protocol.md` unchanged (names only the test).

### Parity record (.autonomy/evidence/MG-860/parity.md)

Before deletion, on the current exports (produced by the old tests in the slot build) and on the planted fixtures:
the old script's MSXML and .NET verdicts (exit code + lines), the new validator's verdicts if libxml2 is usable, else
the skip-path result; informational: verdicts of libxml2's own `xmllint` if one is installed on the host (same schema
engine, offline with an XML catalog mapping the two imports to the vendored files). The `_dotnet` retirement note goes
here. Paths are recorded relative to the slot (no home paths).

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | PASS: MSVC + CMake; libxml2 must be an MSVC build; MinGW builds are rejected as unusable (skip). |
| II Offline, deterministic core | PASS: no network (mapped imports, refused remote URLs, NONET); core untouched. |
| III Modular, safe optional integrations | PASS: optional test-time dependency, never downloaded, skip with reason. |
| IV Verified MIDI correctness | n/a (MusicXML validation retains coverage when libxml2 is present). |
| V Test-first | PASS: guard and fixtures written first; old verdicts recorded before deletion. |
| VI Honest quality, no unsupported claims | PASS: a missing library is a skip, never a pass; parity record states which path ran. |
| VII Provenance and license | PASS: libxml2 license/source recorded; MIT preserved; fixtures original. |

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/860-mg-860-musicxml-schema-validation-with-libxml2/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/validator-cli.md
└── checklists/requirements.md, checklists/build.md
```

### Source Code (repository root)

```text
tools/CMakeLists.txt                          (add_subdirectory(musicxml_xsd))
tools/musicxml_xsd/CMakeLists.txt, musicxml_xsd.cpp
tests/cmake/musicxml_xsd_test.cmake, mcp_musicxml_xsd_test.cmake, musicxml_xsd_skip_reason_check.cmake
tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt, tests/governance/CMakeLists.txt (pointer comment)
tests/fixtures/musicxml/valid/*.musicxml, tests/fixtures/musicxml/invalid/*.musicxml, xsd-4.0/SOURCE.md
scripts/validate_musicxml.ps1                 (deleted)
docs/licenses/THIRD_PARTY_NOTICES.md, docs/licenses/dependencies.json
```

**Structure Decision**: development tool under `tools/` beside `repo_check` and `ledger` (never installed), drivers
under `tests/cmake/` where the old drivers live.

## Assumptions

- A1: The skip exit code is 77; the drivers use `cmake_language(EXIT 77)` (CMake >= 3.29; the host has 4.4).
- A2: The guard is registered in tests/cli/CMakeLists.txt to keep tests/governance/CMakeLists.txt conflict-free; the
  governance file gets a one-line pointer comment, like other moved tests.
- A3: When libxml2 is absent, the drivers skip at once (no export run); exports stay covered by `cli.export` and the MCP
  export tests.
- A4: On this host libxml2 is not available to MSVC (only an MSYS2 MinGW build exists, which the MSVC-only rule
  excludes), so the slot runs the skip path; the libxml2 code path compiles only on hosts that install an MSVC libxml2.
- A5: The `_dotnet` variant is retired: one libxml2 engine replaces MSXML; a second engine is not required by the owner's
  plan.

## Known issues

- K1: On a host without libxml2 the release quality gate item T07 ("Exported MusicXML validates against the official
  schema", scripts/quality_gate.py) reads `export.musicxml_xsd` as not run; release is on hold (OD-4); the lead/owner
  decides whether to install an MSVC libxml2 on the gate host.
- K2: The validator's libxml2 path cannot be compiled or run on the recording host (A4); its correctness rests on code
  review, the libxml2 engine verdicts from `xmllint` (informational), and the guard that runs it wherever it is built.
- K3 (analyze D1): the parity record's `xmllint` column comes from an already-installed MSYS2 (MinGW) libxml2 tool; it
  is informational only (same schema engine), never built, never a test dependency and not evidence for
  `mg_musicxml_xsd` itself.
- K4 (analyze C2): libxml2's exact message for the remote-entity fixture is not pinned; the guard asserts only exit 1
  and `INVALID`.
