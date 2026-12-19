# Contract: `mgl fill`

`midigenesis mgl fill PLAN PROJECT.mgproj --track T --before SECTION --seed N [--bars 1..4] [--strategy S]
(--dry-run | --out-plan FILE --out-project FILE.mgproj)`

Success: exit 0, JSON `{"ok":true,"beforeRevision","afterRevision","fromBar","toBar","notesAdded","notesRemoved",
"notesModified"}`. Refusal: `error: [code] message`, exit 5, no file written. Codes: mgl.fill.unknown_section,
mgl.fill.no_bar_before, mgl.fill.bars, mgl.fill.locked, mgl.fill.section_override, and the transaction's mgl.tx.* codes.
