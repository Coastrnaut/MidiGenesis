# Quickstart (MG-860)

1. `cmake --preset windows-msvc` (prints whether libxml2 was found; tests skip otherwise).
2. `cmake --build --preset windows-msvc-release -j 8`
3. `ctest --preset windows-msvc-release -N -R "^(export\.musicxml_xsd|mcp\.export_musicxml_xsd|governance\.r6_musicxml_xsd_skip_reason)"` -> Total Tests: 3
4. `ctest --preset windows-msvc-release -R "^(export\.musicxml_xsd|mcp\.export_musicxml_xsd|governance\.r6_musicxml_xsd_skip_reason)" --output-on-failure -V`
   - with libxml2: three passes; without: two `Skipped` with `SKIPPED: <reason>`, guard passes.
5. With libxml2: `mg_musicxml_xsd --xsd tests/fixtures/musicxml/xsd-4.0 tests/fixtures/musicxml/invalid/unknown_element.musicxml` -> exit 1, names `not-a-musicxml-element`.
