# b76: zero-cost R19 items (2026-12-10, EST)

Doc-only research work on the R19 items marked "extend RP" in `b70/part-5-7-8-9-11.md` §5. It needs no paid call, no
product change and no RC1 result. R19 rows: steer.md §13.R3 §5 at `origin/round8/integ` 6fad041ef, lines 800-845.
Research uses no `r19-work/` folder (b70 part 5 §9.2), so the outputs are here. Nothing in this folder is committed,
frozen or registered. Merge targets follow b70 part 5 §9.3.

Note: when this work started, the table said "extend 6" (06, 07, 17, 28, 32, 36). Commit 631eb6157 revised it to
"extend 9", adding 15, 19 and 29. Those three already have owners in other lanes and are not duplicated here (see the
last table).

## Files and status

| R19 | File | Status | One line |
|---|---|---|---|
| 06 | `r19-06-tool-route-inventory.md` | partial | All 23 names mapped to registration, side effect, stage, route and transport label at 3190b5597. The route-native list, schema and handler digests and the census are engineering items (part 4 §6.4). |
| 07 | `r19-07-primary-rubric-cases.md` | partial | Q1-Q11 cases: unit, input, tolerance, 11 valid and 42 planted invalid cases, missing rules. Q9's rule is open. Q10 origin classes are not yet in b87. Fixtures are NE5'' engineering work. |
| 17 | `r19-17-limitations-register.md` | partial | 19 rows: all 7 acceptance classes have a source and an impact. 9 rows are slots that fill after T6. 13 outcome-free text proposals are not applied. 4 overstatements are flagged. |
| 28 | `r19-28-preregistration-coverage.md` | partial | Traces 13.R3 §4 (54 items) and 13.R5 §4-§6 (28 items) to the draft, and dispositions all 25 b54 findings. It was checked against **b75 v3**. b87 v4 (96bdb808e) landed while this ran and answers b82, so the trace needs a refresh against v4. b82 has no disposition file of its own; b87's trace table may now serve as one. |
| 32 | `r19-32-readiness-register.md` | partial | 86 prerequisite rows, each with a side, closing evidence and a stop condition. No row is pass. Built from b75 v3; it needs the same refresh against b87 v4 (E20-E24 are new there). |
| 36 | `r19-36-rev-closeout.md` | partial | All 18 REV rows have a disposition: 10 complete, 1 superseded, 4 blocked with limitation, 3 transferred. REV-04 moves to blocked, because the MG-286 raw record is lost. R19-33 is blocked on T6. |

## Items not done here, and what blocks each

| R19 | Blocked by |
|---|---|
| 01 | Evidence: the T6 verdict and released records (b13, b49, b21, b53 are ready). |
| 02 | Evidence: the A-J slots fill only from released evidence (b51 skeleton, b44 queue). |
| 09 | Evidence: the final A-D reuse classes wait on T6 (b40 §7 item 4). |
| 10 | Not an extension. It is a new RP, and the lead must allocate the id first. The non-outcome parts could start from b17 P1-P7 and b3 once that id exists. |
| 11 | Engineering: no Track B leg or EBR-007 record exists yet (H6). |
| 15 | Another lane: the matched-arm contract moved to part 4 §2 and b87 §2.3. FS-D and MG-1133 are the engineering hand-off. |
| 16 | Owner: custodian, salt holder and pool size (b42 decision 3, D-8). |
| 19 | Another lane: the part 4 §9 power table is recomputed by L4 (b88). The b85r6 files in progress cover it. |
| 21 | Owner: a new dated cap and keys (b42 item 11), and the b54 money findings fixed first. |
| 24 | Owner: the O4 listening session, after lane O ends, once the PB-35 / MG-1140 packet tool exists. |
| 25 | Evidence: the b44 queue slots wait on T6. |
| 26 | Evidence: needs R19-01, R19-09 and R19-11. |
| 27 | Evidence: the open b10 rows wait on lane O and the O4 counts. |
| 29 | Another lane: an independent red team of part 4 and v3 is owed (L8). b82 exists, and b87 answers it. It must not be done by the writer of these files. |
| 30 | Owner: the publication decision (b42 item 12, D-9). |
| 33 | Evidence: samples claims from R19-25, R19-26 and R19-09. |
| 37 | Existing RP-194: the X06 documentation cut, run by MG-1099. |

The remaining items (03, 04, 05, 08, 12-14, 18, 20, 22, 23, 31, 34, 35, 38-40) are done, superseded or duplicate per
b70 part 5 §5.2.
