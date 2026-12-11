# REV-17 pre-step: the 113 vs 115 REV-02 narrowing count

Research, 2026-12-09. Read only. Sources: `docs/lab/research-review.md` 10B (lines 692, 693, 697),
`rev17-findings.csv` row at line 148, `rev17-leftovers.md`, `rev18-reconciliation.md`, `rev09-narrowings.md`,
`docs/lab/paper/reviews.md`, and the `wording_log` arrays of `docs/lab/paper/evidence/literature/C01.json` ..
`C20.json`, counted at each commit with `git show`. No other file was edited.

## Result

**113 is right** for the REV-02 reason narrowings. 115 is a text-match count that also picks up two entries that are
not REV-02 narrowings.

| Count | What it counts | Value |
|---|---|---|
| REV-02 narrowings proper | batch 1 (6b10a1e3a) 10 + batch 2 (cc44d8297) 99 + lead follow-ups (2e8329248) 4 | **113** |
| Entries labelled "REV-02 reason narrowing" | the 113, plus the REV-05 C01-R1 pooled-suites settlement (ceb58382d) | 114 |
| Entries whose text contains "REV-02 reason narrowing" | the 114, plus one REV-17 entry that quotes the label | 115 |

Labelled entries, counted at each commit (entries whose text starts with the label, then any text match):

| Commit | Step | Labelled | Text match |
|---|---|---|---|
| 6b10a1e3a | REV-02 batch 1 | 10 | 10 |
| cc44d8297 | REV-02 batch 2 | 109 | 109 |
| 2e8329248 | REV-02 follow-ups (C02-R1, C13-R4, C14-R4, C20-R4) | 113 | 113 |
| ceb58382d | REV-05, MusicConstraintBench pooled-suite caveat | 114 | 114 |
| a620862bd | REV-17 edits | 114 | 115 |
| f68336317 (HEAD) | | 114 | 115 |

## Why the other numbers appear

- **114.** ceb58382d logged the C01-R1 pooled-suites edit under the REV-02 label
  (`C01.json:2750`, "link 3 audit note"). 10B files that edit under REV-05 (`research-review.md:693`, "40 manuscript
  edits in all"). So it is a REV-05 edit with a REV-02 label. `rev17-findings.csv:148` already found this and gave 114.
- **115.** The REV-17 pass's own edit a620862bd added `C17.json:1939`, a "REV-17 citation recheck" entry. Its
  text quotes "(REV-02 reason narrowing, wording_log 102)" as a back-reference. A text search counts it. The REV-17
  summary at `research-review.md:697` used that search after the edit.
- **Cross-check.** REV-17 scope A counts "169 reason narrowings" (`research-review.md:697`). That is 114 labelled
  REV-02 entries plus 55 "REV-08 Toulmin narrowing" entries. The REV-09 narrowings (21 entries, label "REV-09
  narrowing", `rev09-narrowings.md`) came later and are in none of these counts. `rev17-leftovers.md` and
  `rev18-reconciliation.md` state no count.

## Exact fixes (old -> new)

Proposed only. This file edits nothing else. The research lead applies them in one commit.

1. `docs/lab/research-review.md:692`, keep "113 in all" and add after it:
   - old: `... C20-R4 marks Liang et al. as a contrary entry. Next: REV-05 manuscript sentences, then REV-17.`
   - new: `... C20-R4 marks Liang et al. as a contrary entry. (The wording_log holds 114 entries with this label: the
     114th is the REV-05 C01-R1 pooled-suites edit, ceb58382d.) Next: REV-05 manuscript sentences, then REV-17.`
2. `docs/lab/research-review.md:693`, end of the C01-R1 settlement sentence:
   - old: `(link 3 audit note; 40 manuscript edits in all).`
   - new: `(link 3 audit note; 40 manuscript edits in all; the C01-R1 edit is logged in C01.json under the label "REV-02
     reason narrowing").`
3. `docs/lab/research-review.md:697`, last clause of "Not settled":
   - old: `the 10B count of REV-02 narrowings (113) differs from the wording_log count (115).`
   - new: `the 10B count of REV-02 narrowings (113) differs from the wording_log count (115); settled 2026-12-09 in
     rev17-narrowing-count.md: 113 is right, 114 entries carry the label (one REV-05 edit) and 115 also matches a
     REV-17 entry that quotes the label.`
   (Append, not replace, since the line records what REV-17 found on 2026-12-08.)
4. `docs/lab/paper/reviews.md:107-108`:
   - old: `113 reason narrowings in the wording_log (the logs count 115, a gap REV-17 noted).`
   - new: `113 reason narrowings in the wording_log (114 entries carry the label, one of them the REV-05 C01-R1 edit;
     rev17-narrowing-count.md).`
5. `docs/lab/paper/reviews.md:354`:
   - old: `Open: the rerun on the filled manuscript (XR-23); the 113 vs 115 narrowing count; one DOI not checkable offline.`
   - new: `Open: the rerun on the filled manuscript (XR-23); one DOI not checkable offline. Settled: the 113 vs 115
     narrowing count (rev17-narrowing-count.md).`
6. `docs/lab/research-review-audit/rev-status-2026-12-09.md:68`, column "Before that":
   - old: `Before that: the 113 vs 115 narrowing count and the one DOI not checked offline`
   - new: `Before that: the one DOI not checked offline (the 113 vs 115 count is settled, rev17-narrowing-count.md)`
   and in the last column: old `partly (count, DOI)` -> new `partly (DOI)`.
7. `docs/lab/research-review-audit/rev-status-2026-12-09.md:257`:
   - old: `Reconcile the 113 vs 115 narrowing count in the wording_log (REV-02).`
   - new: `Done: the 113 vs 115 narrowing count (rev17-narrowing-count.md; 113 is right).`
8. No change to `rev17-findings.csv:148`. It states 114 and gives fix 2. The CSV has no status column.
9. No change to the claim JSONs. The C01 label stays as logged, since a wording_log is append-only; fix 2 records the
   mismatch instead.
