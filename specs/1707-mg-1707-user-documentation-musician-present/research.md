# Research: MG-1707

## R1. Where the guide list lives
- Decision: a "## Studio words" section in docs/guides/quickstart.md, after "## Next steps" and before the first
  "## Reference:" heading.
- Rationale: the quickstart is the studio's user guide; a section keeps the docs file count unchanged.
- Alternatives: the project glossary in docs/README.md (holds engineering words and is checked by the jargon rule; mixing
  studio words there blurs both); a new file (adds to the 40-file limit).

## R2. Tooltip form
- Decision: `<definition> <hint>` where the hint is the existing one ("(Ctrl+1)", "(Ctrl+Tab)", "(Ctrl+Shift+L); the song
  stays as it is").
- Rationale: FR-004 keeps the shortcut hints that existing tests check (`Ctrl+N`, `Ctrl+Tab`).

## R3. Comparison in the test
- Decision: the test reads the guide from the source tree (MG_DOCS_DIR, as tests/unit already does), parses the bullets
  of the Studio words section and compares each with the list; tooltips are compared by prefix.
