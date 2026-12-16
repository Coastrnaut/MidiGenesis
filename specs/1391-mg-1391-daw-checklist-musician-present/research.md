# Research: The import checklist says what a recorded REAPER import showed

## R1 Source of the facts

- Decision: take the facts only from the REAPER row of the compatibility table in
  `docs/lab/reference/guides/daw-compatibility.md`.
- Facts found there: REAPER 7.86/x64, 2026-12-01, automated script import, 41 files imported twice, SMF export version 2; tracks and
  names, notes (counts, ranges, starts, ends), programs, controller lanes, tempo and meter, and markers agreed with the independent
  reader.
- Rationale: the raw run folder is not in the repository; the guide is the committed statement.
- Alternatives: wait for a new REAPER run. Rejected: no test or build may need REAPER.

## R2 Text from a file or from constants

- Decision: constants in the exporter, compared with the summary by a test.
- Rationale: the installed program cannot read repository files; the comparison stops drift.

## R3 Difference in file versions

- Decision: name the file version of the record (2) and of this export.
- Rationale: a reader must see that the current version was not the one imported.
