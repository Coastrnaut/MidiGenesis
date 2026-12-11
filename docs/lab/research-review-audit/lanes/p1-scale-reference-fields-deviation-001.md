# P1 scale-reference field list, note 001: fixes to the non-writer review, before any field was filled

Date: 2026-12-10 (EST), written before any P1 field was filled from this list. Doc-only research record.

- Applies to: `lanes/p1-scale-reference-fields.md` at commit 9aeddb55b (its fixing commit), git-blob sha256
  b1293e2edef4d50785f0c107e11f83cc2b030fe564444520ffd918efce91cce7 (unchanged at the time of writing).
- Findings from: `lanes/review-closeout-shells.md` at commit bc4958751, git-blob sha256
  7c4ce6e1a1e060b584430c10399c681b97bc6b3beb9e8c30dba50c4debe358d4: P-1..P-4, and X-1, X-2, X-4 as they apply.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md` §1 applies in full.
- Precedence: where this note and the field list differ, this note governs. From this note's commit on, every cited P1
  number carries both shas: the field list's fixing commit (9aeddb55b) and this note's commit. A P1 number cited before
  this note's commit stays under the original wording and is listed beside the new fields, not re-read.
- Exposure statement: as in `lanes/exploratory-closeouts-deviation-001.md`. Disclosed: the author saw one research/paper
  commit subject that names a P1 count of rows not run for funds. The changes below define classes and denominators the
  same way for every lane (shared §1.2) and do not depend on that count.

## 1. Fixes

### P-1: field 10 split by class

Field 10 is replaced by three fields:

| # | Field | Definition | Source type |
|---|---|---|---|
| 10a | Not run (funds) | rows in class 3: zero-token spend refusal on key 4, P1's only key; not rerun | lead's lane log (count only) |
| 10b | Not run (cap) | rows in class 4: refused before dispatch by the binary cap, a dry-run check or the key-room floor | lead's lane log (count only) |
| 10c | Not run (time) | rows in class 5: not started because the hard stop or a time stop came first | lead's lane log (count only) |

Each is "not run": never an rc 3, never a failure, never in the denominator of fields 8 and 9. Rows stopped mid-cell
(class 6) and provider-side rows (class 7) are counted in field 6's line as "stopped mid-cell k" and "provider-side k",
apart from the rc 3 classes. Each segment also gets the balance line of closeouts note L-6: "rows planned = rc 0 songs +
rc 3 rows + other finished rows + 10a + 10b + 10c + stopped mid-cell + provider-side", any gap written "unreconciled,
under review".

### P-2: the set behind fields 8 and 9

- Field 8, USD per row: over rows that reached the model (input plus output tokens above 0), per segment. Mean = billed
  USD of the segment (all attempts) / those rows; max = the largest billed USD of one row over all its attempts.
- Field 9, wall time per song: over rc 0 songs only (field 5), per segment; median by shared rule §1.1 item 5, range
  "min to max". The wall times of rc 3 rows are listed apart as "rc 3 rows: median, min to max". Rows in fields
  10a-10c are in neither field.

### P-3: no rate per segment

All per-segment outcome fields are counts, written "k of n rows sent" per segment. No percentage or rate is written,
per segment or across segments.

### P-4: build identity of the patch

The label carried with every P1 number reads: "P1 scale reference, exploratory, not evidence, optimised build 65bcd68d7
+ p1-stream patch, binary sha256 <first 16 hex characters of field 1 for the segment cited>". A number whose segment has
no field 1 value carries "binary sha256 unknown (lead: reason)".

### X-1, X-2, X-4 applied; inventory sum

- X-1: shared §1.1 (USD per row at 4 decimals, totals at 2, wall time in whole seconds).
- X-2: shared §1.2 through fields 10a-10c and the balance line.
- X-4: every field cites a lead fact under shared §1.3.
- The inventory sum over P1-a and P1-b ("songs delivered and spend summed") stays allowed as counts and USD only. It is
  one line in two segments, not a pooled figure (closeouts note L-1); no rate, mean, median or maximum is formed across
  the segments, because they differ in max_tokens.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| P-1 | major | fixed | §1 P-1: fields 10a, 10b, 10c; balance line |
| P-2 | major | fixed | §1 P-2 |
| P-3 | minor | fixed | §1 P-3 |
| P-4 | minor | fixed | §1 P-4 |

X-1, X-2 and X-4 are disposed in `lanes/exploratory-closeouts-deviation-001.md` and applied here.
Counts in this note: 4 findings (2 major, 2 minor); 4 fixed; 0 deferred; 0 rejected.
