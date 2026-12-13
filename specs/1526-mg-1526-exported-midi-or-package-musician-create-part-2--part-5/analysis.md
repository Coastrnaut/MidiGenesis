# Analysis: Export, import and export again gives the same file

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T007 |
| FR-002 | T001 |
| FR-003 | T002 |

| Finding | Severity | Result |
|---|---|---|
| An empty track is lost at the first import, so the second file cannot equal the first. | medium | The spec names the case and what holds instead. |
| A song without a title gets the name of the file when it is opened, so its second file has another title. The spec and the test did not know this; the test imported without opening the file as a song. | medium | Edge case, FR-001, test and page. |
| SC-001 spoke of "the checked songs" without naming them. | medium | The songs are named. |
| Contract, data model and quickstart left out the conditions of FR-001. | low | Corrected. |

Tried by hand on 2026-12-13 with the built command line: the eight example songs and one longer song of nine parts gave the same file twice, with and without `--song-marks`. Five generated songs without
a title differed only in the title line, and their second and third files were equal. The tests were not run.

Coverage 3 of 3 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
