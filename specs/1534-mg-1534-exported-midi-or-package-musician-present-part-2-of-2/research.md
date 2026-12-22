# Research: MG-1534

## R1 Where the CLI's rewrite lines come from
- Decision: reuse `exporter::midiExportReportText` (src/export/package.cpp:1208), the text `printMidiExportReport` writes.
- Rationale: the CLI already prints exactly these lines (main.cpp:1340 for export-planned, 3115 for midi-export); one source
  means the studio cannot drift.
- Alternatives: parse CLI stderr in the studio (rejected: process launch); a second formatter (rejected: drift).

## R2 Which report holds the read-back
- Decision: a `writtenTracks` key in `export_report.json`, after `fidelity`, null-skipped.
- Rationale: MG-2614 added `fidelity` the same way from the written bytes; MG-1533 kept items unchanged; stems.json is a stored
  manifest whose bytes stay.
- Alternatives: new sidecar file (rejected: one more file for readers to find); stems.json (rejected: copies song values today
  and its bytes are relied on).

## R3 How to prove the read-back is independent
- Decision: a test-only `readbackFault` option that rewrites program-change data to 0 in the written bytes.
- Rationale: the AC fail mode is "the report copies from the song"; only a writer-level fault distinguishes the two.
- Alternatives: comparing with the song only (rejected: cannot detect copying).

## R4 Studio part placement
- Decision: split MG-1534b to the studio window slot (brief rule for src/gui).

## R5 The other export report
- `studio export --export-report` writes a per-file `<file>.export_report.json` (docs/guides/professional.md:691, MG-3524 pairs
  it with the MIDI take). Decision: out of scope here; the AC names the bundle's report. Adding `writtenTracks` there is a
  follow-up candidate (new id), so the MG-3524 pair format stays as recorded.
