# RP-289: where the MGChart paper's numbers come from

Scope: `docs/lab/paper/mgchart-manuscript.md` only. The table is `rp289-number-lineage.tsv`, one row per number and
place in the paper, so a number printed three times has three rows. No number in the paper was changed.

## Run the check

    python -I docs/lab/paper/tools/number_lineage.py

It rereads the paper and the result files under C:/GIT. Exit 1 means a paper number, a source file or a value read from
it no longer agrees with the table. Exit 2 means a source file is missing on this machine. Known mismatches are printed
and do not fail. No existing tool fitted: the MG-824 drift check needs markers this paper does not carry, and
`record_trace.py` follows RC1 record hashes. So this is one new file.

Each row gives the paper line, the number, what it measures, the source file with its sha256, a short expression that
reads the number (`how`), the value found and the paper text used to find the number again (`anchor`). `FILE@hash`
means the first lines of a ledger that only grows, up to the point where it had that hash.

## Result, 2026-12-22

| Class | Rows | Meaning |
|---|---|---|
| match | 493 | equal at the precision printed |
| mismatch | 7 | one number, printed in seven places |
| closed | 49 | the only source named is in a folder this work may not open |
| source not found | 2 | 991, printed twice |
| hand-typed | 2 | no result file named |
| total | 553 | |

Of the 493 matches, 419 are read or recomputed from data files or a folder listing. The other 74 are read from the text
of a report or a printed output. Those 74 show that the paper copied the report correctly, not that the report is right.

## Mismatch

**Directive ids not defined in the format documents: the paper says 17 of 50, the source now says 16 of 50.** Lines 45,
979 ("Seventeen"), 992, 1002, 1102, 1189 and 1272. The source is `MidiGenesis-tmp/research-r/nollm-oracle/sources.md`.
It said 17 in the versions committed on 2026-12-17 from 21:09 to 21:19 EST, and 16 from commit 82788af at 21:34 EST the
same evening, because a contract that defines `take.empty` was then found. The paper dates its count "2026-12-17", which
fits both. The 50 is right.

## Points to decide or know

- **"grades 41 screened metrics" (line 807).** 41 is the number of screened terms in `chart2/clusters.json`. The file
  lists 40 representatives, and each genre grades 6 to 11 of them; the rest are gates. The row is a match because the
  count of screened terms is 41, but "grades" says more than the file does.
- **991 steps (lines 77 and 700).** The paper names no hash or time for this count. The 991st ledger row is dated
  2026-12-17T20:10:56Z, and verdicts up to that time cover 44 steps, as the paper says. I inferred that cut-off, so 991
  itself is not confirmed.
- **Titles possible at velocity spans 119 and 126 (line 749).** Read from `feasibility-1216.md`. The CSV the paper cites
  (hash 56fe4361) was not found in the open folders.

## Not checked

- **Closed:** 373, 350 and 349 first-call counts; the 25/18/7 two-turn counts; the 106/29/94 intervention counts; 397 and
  3 sent-prompt counts; O equal to V2 (200 and 0); 80/63/17 submissions; 21 modified files; RG7 33 to 5; 15 and 169
  candidates and their two hook counts of 0; 120 of 165 on the 16-term score; the 41% speed-up; the R2 design figures
  (175, 1,229, 74, 520, 0.0186, 0.037). They are guarded against edits of the paper only.
- **Hand-typed:** 27 funk lanes (line 143) and seed 2701 (line 255).
- **No row:** numbers quoted from other papers, ids, hashes, dates, decision numbers, thresholds, study design settings
  such as budget caps, most counts written as words, and places marked "[after parity]", which print no number.
- The ledger's own `step.json` files are read for the E1 and writer counts, but their hashes are not in the table.
- Matching a file does not show that the file was made correctly.

## The check catches an edit

In a temporary copy, line 33 was changed from 1,766 to 1,768. The check ended with exit 1 and one failure:

    FAIL line 33: control lines outside scope: paper now says 1,768, the table has 1,766; source says 1766.0 [MidiGenesis-tmp/research-r/r5codex/a-strata.tsv]

A second copy with one Table 3 cell changed (line 489, 34.5% to 35.5%) also gave exactly one failure. The real paper
gives exit 0.

## Resolved by the research lead, 2026-12-22

- **17 or 16 undefined directives:** both are right. sources.md counts 16 directives with no definition. The 17th, take.empty, is
  defined only in an engineering specification, not in a format document, so the paper's "17 not defined by the format
  documents" stands. The sentence now says so. The seven rows stay marked mismatch, because the source file prints 16.
- **41 screened metrics:** the wording now says that each genre uses a subset.
- The steer-dialogue, not-found and hand-typed rows stay as listed.
