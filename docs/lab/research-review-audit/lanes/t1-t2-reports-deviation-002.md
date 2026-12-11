# T1 and T2 report shells, note 002: fixes to non-writer check 001, before any slot was filled

Date: 2026-12-10 (EST), about 22:40, written before any released T1 or T2 file was opened by research and before any
slot of `lanes/t1-t2-reports.md` was filled. Doc-only research record.

- Applies to: `lanes/t1-t2-reports-deviation-001.md` at commit 13aa29726, git-blob sha256
  af7754e8364f5d9f62a988694da1d00ec72668e84278bd857fbb903641b877d8 (unchanged at the time of writing), and through it to
  `lanes/t1-t2-reports.md` (blob 301b1c86...).
- Findings from: `lanes/check-shell-fixes-001.md` at commit 63619cf77, git-blob sha256
  bde6c25d6cd112546d9066f793c68d6df55cbafaf3cea531f1a44785eeec1326: m-4, m-1 and m-8 as they reach the shell. The plan
  changes are in `lanes/t1-t2-analysis-plan-deviation-003.md`.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md` §1 as amended by `lanes/exploratory-closeouts-deviation-002.md` §1.
- Precedence: where this note and note 001 differ, this note governs; the shell is not edited by this note.
- Exposure statement: the author had NOT read `t1-report.md`, rulings-2026-12-10.md, or any T1 or T2 value; otherwise as
  in `lanes/exploratory-closeouts-deviation-002.md`. 0 USD.

## 1. Header lines added (T-1, m-8)

Note 001's header block gets three more lines, filled by the deadline of shared rule §1.8 (step 5):

```
- Deviation 003: `lanes/t1-t2-analysis-plan-deviation-003.md`, commit ____, sha256 ____ (git blob at that commit).
- Report-shell note 002: `lanes/t1-t2-reports-deviation-002.md`, commit ____, sha256 ____.
- Shared rules note 002: `lanes/exploratory-closeouts-deviation-002.md`, commit ____, sha256 ____.
```

The "Later deviations" line then lists 004 onward only (confirms and withdraws), or "none". RT-3 checks every applied
rule against all governing texts in the header.

## 2. Fill rules changed in the shell

- T1.3 sensitivity row (m-4): counts as not accepted class 3 cells and class 7 cells refused before any answer only
  (deviation 003, 003-1). Classes 4-6 and provenance-mismatch class 7 cells stay out and are listed.
- T1.5 gets one more line (m-4): "Wrong-model (provenance) cells: k; pairs excluded: <pair ids>", each cell in the T-8
  entry form, or "Wrong-model (provenance) cells: 0".
- T1.4 rule (a) row (m-1): the threshold cell shows "floor(0.05 x N) of N tools cells that reached the model (shared rule
  §1.6)", with N from 003-2.
- T1.5's "USD per accepted cell" all-cell figure (m-1): over cells that reached the model in the shared meaning,
  labelled "all cells, not the rule (c) set", as before.
- T2.6 and T1.5 operational entries (m-1): an entry for a cell that did not reach the model says so, written "did not
  reach the model".

## 3. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| m-4 | minor | applied in the shell (fixed in deviation 003, 003-1) | §2: T1.3 sensitivity row; new T1.5 wrong-model line |
| m-1 | minor | applied in the shell (fixed in the shared note §1.6) | §2: T1.4 rule (a) row, T1.5 all-cell figure, operational entries |
| m-8 | minor | applied in the shell (fixed in the shared note §1.8) | §1: header lines due by Fri 2026-12-11 06:00 EST or T6, whichever first |

Counts in this note: 0 findings fixed here alone; 3 applied from deviation 003 and the shared note; 0 deferred; 0
rejected.
