# MG-860 (R6-285) parity record: scripts/validate_musicxml.ps1 (MSXML 6, .NET) vs mg_musicxml_xsd (libxml2)

Recorded 2026-12-05 in slot-7 on branch feat/mg-860-musicxml-libxml2. Paths are relative to the repository root
(`out/` is the gitignored scratch tree of the slot). Raw verdict lines: `old-validator-verdicts.txt` (sha256
33955c4bc7a8c0f1f98fd5a2d6c8f997e3a42ceb83148d662b35546e503c6001) and `xmllint-verdicts-informational.txt` (sha256
42bdf9126f0324f8b2c9c70c868bc659815d49c07480c3c4001e4877d36fdcf9).

## Which path ran on the recording host

- **libxml2 for MSVC: absent.** `find_package(LibXml2)` finds nothing at configure time (no vcpkg packages, nothing on
  CMAKE_PREFIX_PATH). The only libxml2 on the host is an MSYS2 ucrt64 (MinGW) build, which the MSVC-only rule excludes
  and which is not on the configure search path. Nothing was downloaded or installed.
- So `mg_musicxml_xsd` is **not built** here and both schema tests run the **skip path**: CTest reports
  `export.musicxml_xsd` and `mcp.export_musicxml_xsd` as `Skipped` with
  `SKIPPED: libxml2 not found by find_package(LibXml2) at configure time (...)` (exit 77), never `Passed`
  (`named-tests.log`). `governance.r6_musicxml_xsd_skip_reason` passes and proves the skip path is a skip.
- Parity of the new validator's own verdicts could therefore not be shown on this host. What was shown:
  1. the old validator's verdicts (both engines) on the current exports and the planted fixtures, below;
  2. informational: libxml2's own checker `xmllint` (libxml2 2.15.4, MSYS2 build, already installed; run with
     `--nonet --schema` and an XML catalog that maps the two schema imports to the vendored files) on the same files:
     the same schema engine `mg_musicxml_xsd` calls;
  3. compile-only: `tools/musicxml_xsd/musicxml_xsd.cpp` compiles with MSVC 19.51 at `/W4 /WX /permissive-` against the
     libxml2 2.15.4 headers (scratch project outside the repository, object file only, nothing linked or run).

## Verdicts

Files: the 5 CLI exports (`export.musicxml_xsd`: presets classical, synthwave, jazz, ambient, plus the tempo/key-change
fixture) and the 4 MCP exports (`mcp.export_musicxml_xsd`: bass, changes, trio, waltz) produced by the old tests on
this tree, the two derived negative controls those tests build, and the committed fixtures of this feature.
sha256 prefixes identify the exact files.

| File | sha256 (16) | Old MSXML 6 | Old .NET | xmllint (libxml2 2.15.4, informational) | New mg_musicxml_xsd on this host | New, designed verdict |
|---|---|---|---|---|---|---|
| cli_ambient | 8226b5efb7c07f87 | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| cli_changes | 7b9c6045e0580322 | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| cli_classical | 709cac55d63347b3 | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| cli_jazz | c4dd3afe2842feaf | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| cli_synthwave | 1902487ea59d530a | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| mcp_bass | a362a03eec5235de | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| mcp_changes | 9bc2ed982c4a6ee4 | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| mcp_trio | d3b32fb1a750f6b3 | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| mcp_waltz | 971e20ab535756cc | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| derived_negative_cli | 2123b415b93ff6b5 | INVALID (1) line 14 `not-a-musicxml-element` | INVALID (1) line 14 `not-a-musicxml-element` | error (3) line 14 `Element 'not-a-musicxml-element': This element is not expected` | skip (77) | INVALID (1), element named |
| derived_negative_mcp | b8926310b92801b2 | INVALID (1) line 11, element named | INVALID (1) line 11, element named | error (3) line 11, element named | skip (77) | INVALID (1), element named |
| valid/minimal | d3fd4b7a3f13a934 | VALID (0) | VALID (0) | validates (0) | skip (77) | VALID (0) |
| invalid/unknown_element (planted) | 23359d60ea7d4df0 | INVALID (1) line 10, element named | INVALID (1) line 10, element named | error (3) line 10, element named | skip (77) | INVALID (1), element named |
| invalid/wrong_root | e58520c7695dc835 | INVALID (1) line 4 `score-timewise-x` not declared | INVALID (1) line 4 not declared | error (3) line 4 `No matching global declaration` | skip (77) | INVALID (1) |
| invalid/malformed | d114c7a1d15a4d1c | INVALID (1) line 12 tag mismatch | INVALID (1) parse error line 12 | parser error (4) line 12 | skip (77) | INVALID (1) |
| invalid/remote_entity | 7b528e7c33f203ca | INVALID (1) line 8 undefined entity | INVALID (1) undeclared entity | **validates (0)** after an I/O warning: it tried to load the remote entity (blocked by `--nonet`) and then accepted the document | skip (77) | INVALID (1): the offline loader refuses the `http://` system id and marks the file invalid |

Agreement: old MSXML, old .NET and libxml2's engine agree on all 15 export and schema cases (9 valid exports and
minimal accepted; both derived negatives, unknown_element and wrong_root rejected, element named where the schema
error is about an element). The one difference is `remote_entity`: libxml2 with default options accepts it after a
failed load, so `mg_musicxml_xsd` was written to treat every refused external resource as an error. That keeps the old
"rejected" verdict and never fetches anything. On a host with an MSVC libxml2 the guard checks this case (exit 1,
`INVALID`).

## Retirement of export.musicxml_xsd_dotnet

MG-142 added `export.musicxml_xsd_dotnet` as a second, independent validator (.NET System.Xml.Schema) next to MSXML 6.
Both were Windows-only engines inside the deleted PowerShell script. MG-860 replaces both with one portable libxml2
engine (owner plan, docs/lab/process/scripts-consolidation-plan.md). The test is retired, not renamed. Its last
verdicts are recorded above (the .NET column): they agree with MSXML on every file. Coverage that stays: the same
exports and negatives through `export.musicxml_xsd` and `mcp.export_musicxml_xsd` with libxml2, where it is installed.

## CTest name list

`ctest -N` before (`ctest-N-before.txt`, 1330 names) vs after (`ctest-N-after.txt`): see `ctest-N-diff.txt`. Expected
and observed: `export.musicxml_xsd_dotnet` removed, `governance.r6_musicxml_xsd_skip_reason` added, every other name
unchanged.

The deliberate removal of `export.musicxml_xsd_dotnet` is also recorded in `tests/r6/process/test-names-before-split.txt`
(1207 -> 1206 names), as docs/lab/engineering/rounds/round6/process-rules.md section 3 requires, so
`governance.r6_test_lists_per_area` stays green.
