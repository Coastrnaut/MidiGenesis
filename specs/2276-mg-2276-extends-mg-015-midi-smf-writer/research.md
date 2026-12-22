# Research: MG-2276

- Decision: the length block is opt-in (`lengthReport`, default off).
  Rationale: export_report.json of existing bundles has golden files (tests/fixtures/r6_export/planted.export_report.json);
  the rule is that existing exports keep their bytes.
  Alternatives: always write it (changes every bundle report and its goldens; rejected).
- Decision: sounded span and end-of-track tick come from the written full_composition.mid, parsed back (readSmf).
  Rationale: the report must describe the file as written, not the song model; a writer that pads or trims is caught.
  Alternatives: the song's notes only (would not see the writer's end mark).
- Decision: arranged length = `Composition::totalBars()`; source "sections" when the song has sections, else "notes".
  Rationale: the same bar count the rest of the product uses.
- Decision: streams are compared event by event (tick, status, meta type, data) by track position.
  Rationale: byte comparison would also flag running-status differences that are not musical; events are what a reader
  sees. Track names are shown from the "after" file (or "before" when removed).
- Decision: the stream check is a library function plus a test; no new CLI command or schema literal.
  Rationale: keeps the interface index unchanged; the revision comparison of the workspace is not changed.
