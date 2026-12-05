# Contract: mg_musicxml_xsd (development tool, never installed)

```
mg_musicxml_xsd --xsd <dir> <file> [<file>...]
```

- `<dir>` must contain musicxml.xsd, xml.xsd, xlink.xsd (vendored MusicXML 4.0 schema).
- stdout: one verdict line per file, in argument order (see data-model.md).
- stderr: schema-load problems and refused external resources (`refused external resource <url>`).
- Exit: 0 all valid; 1 any invalid, unreadable, or schema unusable; 2 usage (missing `--xsd`, no files, unknown option).
- Network: never. Imports `http://www.musicxml.org/xsd/xml.xsd` and `http://www.musicxml.org/xsd/xlink.xsd` resolve to `<dir>`; other schemed URLs are refused; the document DTD is not loaded.

# Contract: schema test drivers

- `-DSKIP_REASON=<text>` given: print `<name>: SKIPPED: <text>`, exit 77, nothing else run.
- Else `-DVALIDATOR=<path>` required: pass prints `musicxml_xsd: OK (libxml2)` / `mcp_musicxml_xsd: OK (<n> documents)`.
