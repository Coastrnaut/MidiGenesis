# Contract: `mg_evidence sources check`

```
mg_evidence sources check --paper-dir DIR [--pdf-dir DIR]... [--rule FILE] [--out-dir DIR] [--public] [--json]
```
- Exit: 0 ran (verdict in result.outcome), 1 internal, 2 usage (including --out-dir inside the paper folder),
  3 io (missing input, unreadable file), 4 parse (malformed JSON, not UTF-8, bad rule file).
- Required inputs: bibliography.bib, sources.json, SOURCES.md, manuscript.md (missing: exit 3 naming the file);
  evidence/literature/*.json optional.
- Reads nothing outside --paper-dir, --pdf-dir and --rule; writes only under --out-dir.
- Error envelope codes: `sources.usage.*`, `sources.io.*`, `sources.parse.*`.

## Tests
| CTest | Acceptance |
|---|---|
| evidence.r8_sources_keys | AC01 |
| evidence.r8_sources_recount | AC02 |
| evidence.r8_sources_claims | AC03 |
| evidence.r8_sources_dispositions | AC04 |
| evidence.r8_sources_privacy | AC05 |
| evidence.r8_sources_equivalence | AC06 |
| evidence.r8_sources_no_network | AC01 negative, FR-009 |
