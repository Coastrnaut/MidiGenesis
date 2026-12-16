# Analysis: A safe export: muted tracks, notation, changed target

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002 |
| FR-002 | T001, T002 |
| FR-003 | T001, T002, T011, T012 |
| FR-004 | T003, T004, T013 |
| FR-005 | T005, T006 |
| FR-006 | T001 |

| Finding | Severity | Result |
|---|---|---|
| `export --exclude-muted` of a song whose tracks are all muted was refused, but had made the missing destination folder already. | medium | Found by hand. The check now comes first (T011, T012). |
| The check of a score that could not be read back listed nothing, like a clean score. | high | Corrected in f22a90a69; FR-004 now asks for it. |
| `studio export` named a left-out muted track only with `--export-report`. | medium | Corrected in 49007ad93; FR-002 now asks for it. |
| FR-004 did not say where the findings are shown, and `export.musicxml` stopped at 100 without a word. | medium | The places are named; the tool gives the number of the rest (T013). |
| The contract sent the reader to `score-check` for all findings; since 11c58f443 that needs `--json`. | low | Corrected. |

Tried by hand on 2026-12-13 with the built command line: one muted track of four. No track file, no score part and no variation holds it; the report and the results of `studio export` (mid, musicxml, package,
production) name it with its 288 notes. All tracks muted: refused with exit 6. The guided export was read, not tried, because it needs the window. The tests were not run.

Coverage 6 of 6 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
