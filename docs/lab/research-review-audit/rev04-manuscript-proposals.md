# REV-04: proposed manuscript changes (X8 disclosure)

Date: 2026-12-09. For the manuscript owner. Not applied: another agent owns `docs/lab/paper/manuscript.md` tonight.
Basis and checks: `rev04-x8-disclosure.md` sections 3, 3a and 3b.

Line numbers are those of the working copy read at 22:07 EST on 2026-12-09 (uncommitted edits on research/paper).
The file is being edited, so search for the old text, not the line. The manuscript uses CRLF line endings; keep them.
Old text is quoted exactly, with the file's own line breaks. New text may be re-wrapped freely.

Most of the earlier REV-04 wording is already in the working copy (the raw-record sentence, Table 7, the marks on
the 58, Limitations item 17, the X38 paragraph). These five changes finish it.

Correction (2026-12-09, red team rev-tonight-redteam.md M4): the taxonomy's code table pools all sources
(taxonomy:2-216, no source field per code), so the X8 codes are a derivation, not a committed fact. Old text, changed:
M1 source cells of the syntax, unknown-name and other-checks rows read "committed error taxonomy" (now "derived from
the committed error taxonomy and P1 results"); the M1 shorter alternative read "committed results (total, the 37 / 9
split and the 9 codes)" (now "committed results (total and the 37 / 9 split); the 9 codes derived from the committed
error taxonomy and P1 results"); the M2 new text read "The 37 / 9 split and the 9 codes are in the committed error
taxonomy." (now "The 37 / 9 split is in the committed error taxonomy; the 9 codes follow from it and the P1 results by
elimination (REV-04)."). M3 says "Sources as in M2" and needs no change.

File abbreviations in the sources: x8 = `docs/lab/paper/exp/x8-results.json`; census =
`docs/lab/engineering/rounds/round6/results/corpus-census.json`; taxonomy =
`docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json`; p1 = `docs/lab/p1/RESULTS.md`.

## M1. Table 7: arm columns, failure classes, corrected sources (requests 1.2-3, 5.4-b)

Lines 657-668. Old:

```text
**Table 7.** X8 denominators.

| Step | Count | Source |
|---|---|---|
| Recorded cells (111 Claude, 118 Qwen; one model answer per cell) | 229 | committed results |
| Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results (total); breakdown by error strings from the lost raw record |
| Accepted with no repair turn | 48 | lost raw record only; cannot be re-checked |
| Accepted after one repair turn (the product's limit) | 77 | lost raw record only; cannot be re-checked |
| Accepted after two repair turns (beyond the product's limit; the harness sent full diagnostics with hints, the product sends codes and locations only) | 58 | lost raw record only; cannot be re-checked |
| Accepted and replayed on the pinned build (conditioned on earlier acceptance; not a success rate) | 183 | committed results |
| Scored for stated attributes (seeds 2026 and 7) | 176 | committed results |
| Seed 99, measures 1-4 and 6 only | 7 | committed results |
```

New:

```text
**Table 7.** X8 denominators. Arms: Claude direct (CD), Claude with tools (CT), Qwen direct (QD), Qwen with tools (QT).

| Step | All | CD | CT | QD | QT | Source |
|---|---|---|---|---|---|---|
| Recorded cells (one model answer per cell) | 229 | 56 | 55 | 59 | 59 | committed results |
| Failed, no plan | 46 | 2 | 0 | 13 | 31 | committed results |
| Failed with no compiler diagnostic | 37 | 0 | 0 | (a) | (a) | committed error taxonomy; the reasons only in the lost error strings |
| Failed on a syntax diagnostic | 4 | 0 | 0 | (b) | (b) | derived from the committed error taxonomy and P1 results |
| Failed on an unknown name (engine, parameter, instrument) | 3 | 0 | 0 | (b) | (b) | derived from the committed error taxonomy and P1 results |
| Failed in other checks (engine precondition, patch overlap) | 2 | 2 | 0 | 0 | 0 | derived from the committed error taxonomy and P1 results |
| Accepted with no repair turn | 48 | 0 | 14 | 6 | 28 | lost raw record only; cannot be re-checked |
| Accepted after one repair turn (within the product's turn limit, not under its repair content) | 77 | 12 | 41 | 24 | 0 | lost raw record only; cannot be re-checked |
| Accepted after two repair turns (beyond the product's limit) | 58 | 42 | 0 | 16 | 0 | lost raw record only; cannot be re-checked |
| Accepted and replayed on the pinned build (conditioned on earlier acceptance; not a success rate) | 183 | 54 | 55 | 46 | 28 | committed results |
| Scored for stated attributes (seeds 2026 and 7) | 176 | 54 | 55 | 42 | 25 | committed results |
| Seed 99, measures 1-4 and 6 only | 7 | 0 | 0 | 4 | 3 | committed results |

(a) All 37 are Qwen; the committed files do not split them between QD and QT. (b) The 7 Qwen coded failures
(4 syntax, 3 names) are not split between QD and QT either. All 9 coded failures came at a repair turn. At each repair
turn the harness sent full diagnostics with hints; the product sends codes and locations only (Section 5.8).
```

Why:
- The old source cell says the 37 / 4 / 3 / 2 breakdown is from the lost raw record. Only the reason words are. The
  37 / 9 split is committed (taxonomy:375-379), and the 9 codes follow from committed files (disclosure section 3a).
- The old 77 row ("the product's limit") can read as "the product would have accepted these". The harness sent fuller
  repair content than the product, so the 77 do not estimate the product (disclosure section 3b).
- Arm columns give the denominators at every stage (request 5.4-b).

Sources per cell:
- Recorded and accepted by arm: x8:6-25 (`recorded_cells`, `recorded_ok`); census:7-15; census:25 (`status_failed` 46).
- Failed by arm: recorded minus accepted.
- 37 / 9: taxonomy:375-379. Claude 2 with a diagnostic, Qwen 7: taxonomy:404-413. Claude 0 without: 2 - 2.
- Codes of the 9: taxonomy:49-66, 68-87, 91-131, 135-152, 177-215, with the two P1 codes removed (p1:14, p1:16).
- Repair-turn rows: lost raw record; as recomputed before the loss, fact-audit-D.json:877
  (`docs/lab/paper/archive/review-wave2/`).
- Scored by arm: x8:1776, 1798, 1820, 1842, 1864, 1886, 1908, 1930 (`realised`, seeds 2026 and 7).
- Seed 99: accepted minus scored, by arm.

Shorter alternative if the table must stay three columns: replace only two rows.

```text
| Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results (total and the 37 / 9 split); the 9 codes derived from the committed error taxonomy and P1 results; the reasons for the 37 only in the lost raw record |
```

```text
| Accepted after one repair turn (within the product's turn limit, not under its repair content) | 77 | lost raw record only; cannot be re-checked |
```

## M2. Section 5.8, the failure sentences (failure classes; request 5.4-b)

Lines 641-646. Old:

```text
Of these 46, 37 failed with no compiler diagnostic (by their error strings, on the output budget or the tool protocol; those
strings were in the lost raw record), 4 on syntax
(all after truncated earlier turns, also by the lost error strings), 3 on unknown names and 2 in other checks (an engine precondition after validation
and a patch overlap); failed cells keep an error string with code and position, not the rejected text, and repair-turn
diagnostics were not recorded. Grammar-constrained decoding could have prevented at most the 4 syntax failures, or
7 with the engine and theme names enumerated in the grammar.
```

New:

```text
Of these 46, 37, all Qwen, failed with no compiler diagnostic (by their error strings, on the output budget or the tool
protocol; those strings were in the lost raw record). The other 9 ended on a compiler diagnostic at a repair turn,
none on the first turn: 4 Qwen on syntax (all after truncated earlier turns, also by the lost error strings), 3 Qwen
on unknown names (an engine, a parameter and an instrument) and 2 Claude direct in other checks (an engine
precondition after validation and a patch overlap). The 37 / 9 split is in the committed error taxonomy; the 9 codes
follow from it and the P1 results by elimination (REV-04). Failed cells keep an error string with code and position, not the rejected text, and repair-turn
diagnostics were not recorded. Grammar-constrained decoding could have prevented at most the 4 syntax failures, or
7 with the engine, parameter and instrument names enumerated in the grammar.
```

Why:
- "all Qwen": both Claude failures carry a diagnostic (taxonomy:404-408), so 44 - 7 = 37 Qwen.
- "at a repair turn, none on the first turn": each of the 7 codes has an empty `first` field and a `repair` count
  (taxonomy:72-215).
- "an engine, a parameter and an instrument": the committed codes are `mgl.sem.unknown_engine`,
  `mgl.sem.unknown_param` and `mgl.arr.unknown_instrument` (taxonomy:49-66, 177-215). The old text says "engine and
  theme names". No committed file names a theme. If the "theme" reading came from the raw error strings, keep it but
  add "(by the lost error strings)"; otherwise use the new wording.
- "Claude direct": Claude with tools had no failures (x8:12-13).

## M3. Section 7.2, Plan (C01), the observed failures

Lines 924-926. Old:

```text
recorded cells produced an accepted plan; of the 46 failures, 37 failed on the output budget or the tool protocol and
4 on syntax (by error strings from the lost raw record).
```

New:

```text
recorded cells produced an accepted plan, after up to two repair turns where the product allows one; of the 46
failures, 37 (all Qwen) ended with no compiler diagnostic, on the output budget or the tool protocol by their lost
error strings, and 9 on a compiler diagnostic at a repair turn (4 syntax, 3 unknown names, 2 other checks).
```

Why: the old sentence drops 5 of the 9 coded failures, so its counts do not add to 46, and it gives no acceptance
condition. The new one matches Section 5.8 and Table 7. Sources as in M2.

## M4. Section 8.2, Limitations item 17

Line 1105. Old:

```text
   tool-call counts and the 125 within one turn came only from the raw file and cannot be re-verified. A regenerated
```

New:

```text
   tool-call counts, the 125 (48 + 77) accepted within the product's one-turn limit and the reasons for the 37
   failures without a diagnostic came only from the raw file and cannot be re-verified. A regenerated
```

Why: "the 125" is no longer stated anywhere else in the working copy, so it needs its definition here. The reason
words for the 37 are also raw only (disclosure section 2, row 5).

## M5 (optional). Abstract, the 58

Line 39. Old:

```text
and Qwen (of 229 recorded cells; 58 (Section 5.8) needed a second validator-guided repair, beyond the product's limit of one). All
```

New:

```text
and Qwen (of 229 recorded cells; by a record since lost, 58 needed a second validator-guided repair, beyond the product's limit of one; Section 5.8). All
```

Why: the Scope paragraph (line 757) and the Conclusion (line 892) mark the 58 as a lost-record count; the abstract only
points to Section 5.8. Use this only if the abstract has room.

## Not proposed

- No change to the 48 / 77 / 58 or the per-arm split. They cannot be re-verified and are not corrected. The X38
  regenerated corpus is a new sample; it can give a new, labelled split once its re-measurement is committed (post-run),
  but it cannot confirm or correct these (disclosure section 5).
- No change to Section 9 item 4 (line 1120) or Section 5.8 "X8 therefore asks whether accepted plans stay valid":
  both already state that X8 is conditioned on acceptance.
