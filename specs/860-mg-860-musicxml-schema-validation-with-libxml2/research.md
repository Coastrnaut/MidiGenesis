# Research: MusicXML schema validation with libxml2 (MG-860)

## R1 Validator engine
- Decision: libxml2 XML Schema API (`xmlSchemaNewParserCtxt`, `xmlSchemaParse`, `xmlSchemaNewValidCtxt`, `xmlSchemaValidateDoc`).
- Rationale: owner plan (docs/lab/process/scripts-consolidation-plan.md) names libxml2 (MIT); standard C API, portable.
- Alternatives: MSXML/.NET (Windows-only, rejected by the portable rule); Xerces-C (Apache-2.0, heavier, not named); hand-written XSD subset (unsound).

## R2 Offline resolution of the schema imports
- Decision: custom external entity loader mapping the two `http://www.musicxml.org/xsd/*.xsd` import locations to the vendored files; any other schemed URL refused; documents parsed with `XML_PARSE_NONET` and without DTD loading.
- Rationale: matches MSXML's `resolveExternals=false` and the old script's "no resolver"; zero outbound connections.
- Alternatives: XML catalog file (needs environment configuration, easy to miss); rewriting the schema (forbidden: the XSD stays unmodified).

## R3 Skip semantics
- Decision: configure-time reason in a global property; drivers exit 77 via `cmake_language(EXIT 77)`; tests carry `SKIP_RETURN_CODE 77`.
- Rationale: CTest reports "Not Run (Skipped)", never "Passed"; the reason is in the output.
- Alternatives: `SKIP_REGULAR_EXPRESSION` (works, but the owner's rule names SKIP_RETURN_CODE); not registering the tests (hides them, test-count check would fail).

## R4 Toolchain usability
- Decision: under MSVC a found library ending in `.a` (MinGW) is treated as unusable -> skip with that reason.
- Rationale: MSVC-only rule; a MinGW import library would fail at link time and break the build.

## R5 Host availability (2026-12-05)
- No MSVC libxml2 on the recording host (no vcpkg packages, nothing on CMAKE_PREFIX_PATH); an MSYS2 ucrt64 libxml2 and its `xmllint` exist but are MinGW builds. The slot therefore runs the skip path; `xmllint` (same engine) gives informational verdicts in the parity record.
