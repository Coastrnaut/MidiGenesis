# Quickstart: MG-195 Audio and export tools

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|export"
```

Expected: `test_mcp_export` (confirmation required, no file written, MIDI and MusicXML equal the library, preview equals the
library render), `mcp.export_musicxml_xsd` (MCP MusicXML valid against MusicXML 4.0, negative control rejected),
`core.mcp_standalone` (MG-195 step), `mcp.stdio_*` goldens.

Manual: start `midigenesis_mcp --root <dir> --grant export.render`, open a session and project, call `export.midi`; without
`--grant export.render` the same call returns `mcp.export.not_confirmed`. See [contract](contracts/export-tools.md).
