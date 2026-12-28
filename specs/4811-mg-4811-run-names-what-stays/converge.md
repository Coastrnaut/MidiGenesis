# Converge: MG-4811, a script run says what stays

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4811.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 1 blocking (a sentence in the spec: FR-009 against the contract), 4 formal points |
| closeout/judge-compose-repairs.md | outside reader, 2026-12-27 | 7fda87e47a | FR-009 against the contract: settled; requirements.md now also "testable and unambiguous". Still lacking: planted faults, logs named in the papers, the owner's yes |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | readings confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | all five faults of 4811 caught (four at 7fda87e47a in judge-faults-36.md; one at 69ac74aed6); boxes that may be ticked listed in its part 3 |

The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading).

## Converge table (closeout/g10-compose/MG-4811.md, at 047640570a)

| FR | Code (studio_script.cpp unless named) | Test | Verdict |
|---|---|---|---|
| 001, 002 a missing transcript names the changed branches | `missingTranscriptText`, `changesText`, `renewChanges` | S1, S2, S4, S6 | met |
| 003 a refused line names the lines that were kept | `keptNote`, `noteChanges` | S6, S7, S9 | met |
| 004 `--atomic` names the draft | `keptNote`, `notCommitted` | S3, S7, S9, S10 | met |
| 005 the result comes with the error | `cmdRun`, `errorResult` | S1, S2 | met |
| 006 the place is tried before the first line | studio_core.cpp `checkOutputPlace`, `checkReplaceable` | place_tried_first: folder, read-only, open, normal | met |
| 007 the general text names the file, not the song | studio_core.cpp:453 | all S-cases: never "not changed" | met |
| 008 codes and format stay | - | codes are compared | met |
| 009 on a copy nothing is named as kept | `keptNote`, `onCopy` | S5, S8 | met as the contract says (the spec sentence was repaired later, see below) |
| 010 another program's version isn't counted | versions right before and after each line | S9, S10 | met |

Reader: `backlog.mg_4811.names_what_stays` and `place_tried_first` passed in the builder's final log. They compare the answer with the song's real versions.

Money and lost work (same reading): no gap in this feature. Known gap beside it: `proposals accept` inside `studio run --atomic` still writes to `main` before the script has ended (MG-5101, spec only); MG-4811 names that change truthfully.

## Later readings
- judge-compose-repairs.md: FR-009 against the contract settled; "testable and unambiguous" met.
- judge-faults-34a.md, part 3: messages.md CHK001-015 and the other 15 items of requirements.md (from the readings above); T001-T012 and T014-T016 (readings above and gate 10); T013, all five faults; outcome box met (SC-001, 002 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-003 by the faults). Nothing stays open there.

## What stayed open
- The owner's yes for the texts listed at the end of closeout/g10-compose/MG-4811.md (contracts/texts.md; `keptNote`, `missingTranscriptText`; studio_core.cpp :409, :429, :453).
- No test reaches the answer when the versions can't be read; quickstart.md doesn't say so (judge-compose-repairs.md: one line, not blocking; judge-faults-34a.md small points).
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
