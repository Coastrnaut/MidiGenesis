# Contract: archive data-only renders (MG-676)

- Export: `ArchiveRequest.renders` (default true) adds `renders/index.json` and per distinct head revision
  `renders/<rev>.mid` and `renders/<rev>.notes.json`; `ArchiveReport.renderBytes` and `renderedHeads` report the cost.
  Off: the MG-353 layout exactly.
- Names: `validArchiveRenderName`: `renders/index.json` | `renders/rev_<uuid>.mid` | `renders/rev_<uuid>.notes.json`;
  other `renders/` names: `ws.archive.entries` (inspect and import).
- Inspect: render entries hash- and size-checked (`ws.archive.hash`), extracted to `<scratch>/renders/`.
- Import: render entries allowed (asset size cap), ignored.
- Database-free read: `readArchiveRenders(archive)`: errors `ws.archive.format`, `ws.archive.entries`,
  `ws.archive.manifest`, `ws.archive.crc`, `ws.archive.hash`, `ws.archive.limit` (an entry over 16 MiB); no database
  is opened.
- Privacy: renders carry notes, track names, channels and programs only.
