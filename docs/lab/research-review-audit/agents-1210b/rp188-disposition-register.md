# RP-188: disposition register for the RC1 internal first draft (manuscript + technical report)

Doc-only research record for RP-188 (`specs/rp-188-rc1-internal-first-draft`), 2026-12-10 (EST). Input commit:
research/paper 28f76ee28; `docs/lab/paper/manuscript.md` (MS) and `docs/lab/paper/technical-report.md` (TR) are
unchanged since ca2cbeb8c. "Where now" lines are at 28f76ee28. Outcome-blind: no run output, cells file, MidiGenesis-out
folder, rulings file or holdout path was read. Every commit below resolves on research/paper (`git cat-file -t`).
Independent re-check of the changed places: `rp188-recheck.md` (this folder).

Status values: applied; applied with a change; closed by a later pass; blocked (T6); carried; not applied.

## Prior passes (not re-dispositioned here)

| Review (commit) | Findings | Fix record (commit) | Result |
|---|---|---|---|
| b115 TR line review (7d54fe917) | 24 (B 3, M 11, m 10) | b117 (2b53c3a4d) | 21 applied, 2 partial, 1 held outcome-blind |
| b118 MS line review (bd7e7220c) | 29 (major 8, minor 21) | b123 (6a83a9586) | 27 applied, 2 partial (#4 §62 breakdown not given; #16 bare file names left) |

## b139 TR peer-style review (682ffa208): 17 findings, fixed in b142 (ca2cbeb8c)

| Id | Sev. | Status | Where now | Commit | Reason / note |
|---|---|---|---|---|---|
| F1 | major | applied | TR 25-29 (Reading guide) | ca2cbeb8c | b142 row F1 |
| F2 | major | applied | TR 33-48 (Glossary) | ca2cbeb8c | b142 row F2 |
| F3 | major | applied | TR 466-471 (2.5), 1409-1411 (6.11), 1446-1448 (T10 caption), 1694-1716 (limitation 14); MS 1374 (item 19) | ca2cbeb8c | b142 rows F3, F3 (MS) |
| F4 | major | applied | TR 1982-1994 | ca2cbeb8c | b142 row F4; "limitation 10" written as "manuscript limitation 10" |
| F5 | major | applied with a change | TR 637-640, 663, 665 | ca2cbeb8c | b142: the sentence names items 26-28 among the five changes without an item number |
| F6 | minor | applied | TR 80, 83 | ca2cbeb8c | later L3 fix (4cd677201) touched the same paragraph; both hold |
| F7 | minor | applied | TR 436 | ca2cbeb8c | `mainwindow.cpp:1344` |
| F8 | minor | applied | TR 2008-2009 | ca2cbeb8c | skipped-by-design wording |
| F9 | minor | applied with a change | TR 940-943 | ca2cbeb8c | b142: counts removed (only in review records); ENERGY clause made precise |
| F10 | minor | applied | TR 633 | ca2cbeb8c | "Every X1-X8 experiment" |
| F11 | minor | applied with a change | TR 1549-1552; RQ01, RQ04, RQ05, RQ11 rows 1558-1561 | ca2cbeb8c | b142: "None became an RC1 entry" dropped (not checkable outcome-blind) |
| F12 | minor | applied | TR 1834-1835 | ca2cbeb8c | |
| F13 | minor | applied | TR 853; MS 609 | ca2cbeb8c | |
| F14 | minor | applied | TR 1045 | ca2cbeb8c | |
| F15 | minor | applied | TR 1876-1878, 1881 | ca2cbeb8c | |
| F16 | minor | applied with a change | TR 1692-1716 (9.2a) | ca2cbeb8c | b142: number 14 kept so no other limitation renumbers |
| F17 | minor | applied | TR 61 | ca2cbeb8c | |

Totals: 17 of 17 dispositioned (applied 13, applied with a change 4, not applied 0).

## b133 MS/TR consistency review (455967288): 15 items, fixed in b137 (4cd677201) and b138 (75b5553dc)

| Id | Sev. | Status | Where now | Commit | Reason / note |
|---|---|---|---|---|---|
| J1 | major | applied | MS 539, 565-567, 1055-1058, 1485; TR 698, 701 | 4cd677201 | `paper/deviations.md` on research/paper now also has items 53-54 (286-290) |
| J2 | major | applied | MS 1055, 1093-1096 | 4cd677201 | deviation item 53 (cap 195.00 USD) |
| J3 | medium | applied | MS 1362, 1398-1399 | 4cd677201 | dated "as of 2026-12-10 evening" (no lane start fact added) |
| J4 | medium | applied | TR 22 | 4cd677201 | "Rulings §N" defined |
| J5 | medium | applied | TR 46 (glossary, ca2cbeb8c), 1412 | 4cd677201 | |
| J6 | medium | applied | TR 2031-2033 | 4cd677201 | |
| J7 | medium | applied | TR 1525-1527 | 4cd677201 | |
| L1 | low | applied | TR 703 | 4cd677201 | |
| L2 | low | applied | MS 913; TR 1438 | 4cd677201 | |
| L3 | low | applied | TR 83, 84 | 4cd677201 | |
| L4 | low | applied | MS 1409-1410 | 4cd677201 | |
| L5 | low | closed by a later pass | MS 1535 | 75b5553dc | b138: T1 added (designed after earlier results) |
| L6 | low | applied | TR 2119 | 4cd677201 | |
| L7 | low | closed by a later pass | MS 1619; TR 1797 | 75b5553dc | b138: 124 now, 110 at the pin |
| L8 | low | closed by a later pass | MS 731; TR 1192, 1427-1428, table P1a row | 75b5553dc | b138: one range `:161-165`; 148,284 of 156,372 |

Totals: 15 of 15 dispositioned (applied 12, closed by a later pass 3, not applied 0).

## RP-C paper patches folded into RP-188 (b29 line 70)

| Id | Status | Source | Follow-up |
|---|---|---|---|
| R19-10 claim-matrix reconciliation | carried | `b29-13r3-research-response.md:88` (assertion outline byte-identical; rows keyed to reason ids); `b70-r4-research-input.md:213` ("Evidence cells that need outcomes after T6"); `b76/README.md:30` (needs its own RP id) | Non-outcome rows: a later research feature with its own id (lead allocates); evidence cells after T6 |
| R19-25 internal manuscript patch (b7 M1-M36, b44 queue) | blocked (T6) | `b76/README.md:37` ("the b44 queue slots wait on T6"); `b70-r4-research-input.md:1186` | RP-192 / T6 fill of the MS slots listed in `rp188-recheck.md` |
| R19-26 technical-report patch (tables with denominator, version, status) | blocked (T6) | `b76/README.md:38` (needs R19-01, R19-09 and R19-11); `b70-r4-research-input.md:1187` | RP-192 (R19-01, R19-09) and the reproduction record (R19-11) |
| R19-27 songwriter-guide rules (extends b10) | blocked (T6) | `b76/README.md:39` (open b10 rows wait on lane O and the O4 counts) | after lane O and T6 |

Totals: 4 of 4 dispositioned (carried 1, blocked 3); none closed by assertion.

## This feature's own edits

None to MS or TR: the re-check (`rp188-recheck.md`) found no unsupported or contradicted place. If the lead later
applies a fix under RP-188, its commit is recorded here as "this feature's commit".
