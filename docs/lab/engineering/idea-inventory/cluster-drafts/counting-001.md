# Counting 001: selection/lock preview with post-edit audition (steer.md 11.7.69 item 3)

Codex proposed this candidate as possibly larger than any of the 34 drafts. This file measures its overlap in two ways: by unique source rows, and by workflows that can fail independently. It then ranks the result against drafts-002.md. Static reading only. No ids are allocated.

## Method

1. **Rows searched.** Every b row in reader-receipts/claude-ledger-crosswalk*.tsv on review/discovery 064db2fb2 (engineering and Codex waves 001-017).
2. **Term screen.** Each row's acceptance text was searched for two groups of terms:
   - **Preview side** (320 rows match): lock, selection, selected bars/region/track/notes, scoped edit/request/regeneration, preview.
   - **Audition side** (464 rows match): audition, listen, hear, playback, before/after, pre-/post-edit.
   - 71 rows match both sides.
3. **Reading.** All 71 rows were read in full. A row counts as part of the intersection only when it asks for both of these on the same edit:
   - a preview of the selection or lock scope;
   - an audition of the result.

   That leaves 31 rows. The other 40 do not count:
   - accessibility of playback state (selection kept during theme switch or monitor loss);
   - album order;
   - blind-listening study design;
   - preview of the provider payload;
   - control sweeps;
   - one side only in substance.
4. **Workflow split.** Each of the 31 rows was assigned to the workflows it describes. The same merge key as the drafts applies: action, preconditions, artifact and observable acceptance must coincide. A row that names two workflows is counted in both.
5. **Limits.** Rows that describe the workflow without either term group are missed. The 40 excluded rows remain b rows in their crosswalk files.

## Result

- **Intersection:** 31 unique crosswalk rows from 26 unique source files.
- **Overlap with drafts:** none of the 31 is a member of any draft in drafts-002-index.tsv.
- **Workflows:** six independently failing workflows. One implementation could pass any one of them and fail the others.

| workflow | what fails independently | rows | unique source files |
|---|---|---|---|
| W1 Scope preview before the edit | The preview shows which bars, tracks and notes the selection and locks protect. It can be wrong while the edit itself is correct. | 7 | 7 |
| W2 Boundary and join audition after a scoped regeneration | Both joins are heard and sustained notes across the selection edge are kept. A correct in-range edit can still spill or cut a tail. | 8 | 8 |
| W3 Pre/post A/B of the edited region | The edited region is heard against the prior revision with identical renderer, gain and position, with exact preserved and changed event counts. | 15 | 13 |
| W4 Auditioned revision equals accepted revision | Under concurrent edits, rebase or a late answer, the musician accepts exactly the revision they heard; a stale one is refused or re-previewed. | 9 | 9 |
| W5 Rejected or alternative takes kept for audition | A rejected variant or abandoned phrase stays playable against the current head with its source revision. | 4 | 4 |
| W6 Downstream impact preview | Before applying a harmony change, the bars and locked tracks it affects are shown and flagged for audition. | 2 | 2 |

Rows per workflow:
- **W1:** CX011-0004, CX012-0006, CX012-0059, CX014-0117, CX015-0446, CX016-0258, CX017-0014.
- **W2:** CX011-0005, CX012-0024, CX012-0059, CX012-0103, CX015-0369, CX017-0014, CX007-0065, CX007-0194.
- **W3:** CX011-0004, CX011-0076, CX012-0006, CX012-0103, CX012-0263, CX014-0117, CX014-0248, CX014-0257, CX015-0092, CX015-0446, CX016-0059, CX016-0060, CX016-0089, CX007-0066, CX007-0194.
- **W4:** CX011-0005, CX013-0180, CX013-0306, CX014-0134, CX014-0245, CX015-0010, CX015-0254, CX016-0060, CX017-0004.
- **W5:** CX011-0005, CX012-0006, CX012-0263, CX015-0255.
- **W6:** CX016-0258, CX007-0203.

## Ranking against the 34 drafts

Unique source rows and unique source files are counted per draft from drafts-002-index.tsv.

| rank by rows | cluster | rows | unique source files | note |
|---|---|---|---|---|
| 1 | candidate as one cluster (union) | 31 | 26 | Not a valid draft under the merge key: it spans six workflows. |
| 2 | DRAFT-01 | 27 | 27 | 25 of its 27 files are one fixture folder (e17-transition-variants): 3 source folders. |
| 3 | W3 Pre/post A/B | 15 | 13 | The largest valid draft from the candidate. |
| 4 | DRAFT-02a | 14 | 13 | Ties W3 on unique source files. |
| 5 | W4 Auditioned = accepted revision | 9 | 9 | Ties DRAFT-02b, 04a and 05a on rows. |
| 6 | DRAFT-02b, 04a, 05a | 9 each | 8, 9, 9 | |
| 7 | W2 Boundary audition | 8 | 8 | Ties DRAFT-03a. |
| 8 | W1 Scope preview | 7 | 7 | Ties DRAFT-06b, 07a, 09a. |
| later | W5 (4), W6 (2) | | | |

## Reading

- **As one cluster** the candidate is the largest by rows (31) and by unique source files (26). Codex's size estimate holds for the union.
- **By independently failing workflows** it is six drafts, not one:
  - W3 ranks first by distinct sources once DRAFT-01's single fixture folder is taken into account.
  - W4 and W2 sit in the upper third.
- **Proposal:** draft W1-W6 as drafts-003 under the same merge key, each with one passing and one failing fixture per acceptance row. W3 and W4 should come first.
- **Related items:**
  - W4 is close to the stale-revision refusal of MG-329 compare-and-commit and to the pending MG-1059 (R8F14 scoped regeneration). Each needs its candidates checked before it is called b.
  - W2 overlaps the sustained-note case added to DRAFT-01 (11.7.69 case 01) only in fixture style, not in artifact.
