# P1 scale-reference field list, note 002: fixes to non-writer check 001, before any field was filled

Date: 2026-12-10 (EST), about 22:40, written before any P1 field was filled from the list. Doc-only research record.

- Applies to: `lanes/p1-scale-reference-fields-deviation-001.md` at commit 13aa29726, git-blob sha256
  4bdb548e41bbab3da6e959a27f142faa88f55ab3310b848019427990984e4490 (unchanged at the time of writing), and through it to
  `lanes/p1-scale-reference-fields.md` at 9aeddb55b (blob b1293e2e...).
- Findings from: `lanes/check-shell-fixes-001.md` at commit 63619cf77, git-blob sha256
  bde6c25d6cd112546d9066f793c68d6df55cbafaf3cea531f1a44785eeec1326: m-6, and M-1 and m-1 as they apply to P1.
- Shared rules: note 001 §1 as amended by `lanes/exploratory-closeouts-deviation-002.md` §1.
- Precedence: where this note and note 001 differ, this note governs. Every cited P1 number from this note's commit on
  carries the shas of the field list (9aeddb55b), note 001 and this note.
- Exposure statement: as in `lanes/exploratory-closeouts-deviation-002.md`. Disclosed as in note 001: a commit subject
  seen earlier by the research lead named a P1 count of rows not run for funds; this author saw only a later subject
  saying so, without the count. The definitions below do not depend on it. 0 USD.

## 1. Fixes

### m-6: "other finished rows" in the balance line

In note 001's balance line, the terms mean, per segment:

- "rc 0 songs": field 5, class 1 rows ending rc 0 with a written .mid;
- "rc 3 rows": class 1 rows ending rc 3 with a model failure code (the rows of field 6). A row that ended rc 3 with a
  spend refusal, cap or budget code after dispatch is class 6 and is counted only as "stopped mid-cell";
- "other finished rows": class 1 rows ending rc 0 with no written .mid. Each such row is listed by row id beside the
  balance line. If there are none, the term is written 0.

Every other row is in exactly one of 10a, 10b, 10c, stopped mid-cell or provider-side. A row that fits none of these is
not added anywhere: it is listed by row id, and the gap is written "unreconciled, under review", never 0.

### M-1 applied: P1 stays per segment

P1-a and P1-b are one line in two segments. The shared settings list (`lanes/exploratory-closeouts-deviation-002.md`
§1.5: binary sha256, model id, effort, protocol or driver version, key) does not loosen note 001: no rate, mean, median
or maximum is ever formed across P1-a and P1-b, whatever the five settings show, because they differ in max_tokens.
Fields 8 and 9 stay per segment. The inventory sum (counts and USD only) stays allowed, labelled "line total (sum of
segments)".

### m-1 applied: field 8's set

Field 8 is over rows that reached the model in the one shared meaning (§1.6 of the shared note: input plus output tokens
above 0, summed over every request of every attempt of the row). This equals note 001's wording "input plus output
tokens above 0" with the attempts made explicit; no P1 set changes.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| m-6 | minor | fixed | §1 m-6: "other finished rows" = class 1 rows ending rc 0 with no written .mid, listed by row id; class 6 rc 3 rows counted once |
| M-1 | major | applied (fixed in `lanes/exploratory-closeouts-deviation-002.md` §1.5); P1's stricter rule kept | §1 M-1 applied |
| m-1 | minor | applied (fixed in the shared note §1.6) | §1 m-1 applied |

Counts in this note: 1 finding fixed here (minor); 2 applied from the shared note; 0 deferred; 0 rejected.
