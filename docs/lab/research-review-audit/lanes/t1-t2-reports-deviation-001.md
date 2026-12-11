# T1 and T2 report shells, note 001: fixes to the non-writer review, before any slot was filled

Date: 2026-12-10 (EST), written before any released T1 or T2 file was opened by research and before any slot of
`lanes/t1-t2-reports.md` was filled. Doc-only research record.

- Applies to: `lanes/t1-t2-reports.md` at commit c37055734, git-blob sha256
  301b1c86879b88b117234f656ab8c713fa3e3998eb4032176ce5b5c6bd17f138 (unchanged at the time of writing).
- Findings from: `lanes/review-closeout-shells.md` at commit bc4958751, git-blob sha256
  7c4ce6e1a1e060b584430c10399c681b97bc6b3beb9e8c30dba50c4debe358d4: T-1 and T-8 (report shell). T-2..T-7 are plan
  fixes in `lanes/t1-t2-analysis-plan-deviation-002.md`.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md` §1 applies in full.
- Precedence: where this note and the shell differ, this note governs; the shell is not edited by this note.
- Exposure statement: the author had NOT read `t1-report.md`, rulings-2026-12-10.md, or any T1 or T2 value; otherwise as
  in `lanes/t1-t2-analysis-plan-deviation-002.md`. 0 USD.

## 1. Fixes

### T-1: the header pins every governing text

The header's "Analysis plan" line is filled, before any released file is opened, as one line per governing text:

```
- Analysis plan: `lanes/t1-t2-analysis-plan.md`, commit c37055734, sha256 75715233d34f50b01175c146778bb9ca49fec62400c40a8fb755ca43e96eed37.
- Deviation 001: `lanes/t1-t2-analysis-plan-deviation-001.md`, commit 848405f37, sha256 a0b3514750753e49f898b5a2b4f3dd5f72838a73a13e232e2551671642002adf.
- Deviation 002: `lanes/t1-t2-analysis-plan-deviation-002.md`, commit ____, sha256 ____ (git blob at that commit).
- Later deviations (003 onward, each with its first-line exposure answer): ____ or "none".
- Report-shell note: `lanes/t1-t2-reports-deviation-001.md`, commit ____, sha256 ____.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md`, commit ____, sha256 ____.
```

At the time of writing, the LF bytes of deviation 002 hash to
840974e1eaa7c91d2a765bd478b1f6139134c492d4e55125ea98c3f9ae5b89f0 and those of the shared-rules note to
009227f4e1b5e9f42bb2f8f26275bd5d5e924bf7616d833ef4e7e5d75d8b1c3a. The header uses the committed git-blob values; if they
differ from these, the difference is recorded beside them. RT-3 checks every applied rule against all governing texts
in the header.

### T-8: the key of each attempt

T1.5's "Operational events" line and T2.6's operational lines are filled as one entry per event: "cell or row id;
attempt n; key k; class (shared §1.2); time EST; folder", with the key from a lead fact cited under shared §1.3. The
same entry form is used in T1.5 "Exclusions and missing pairs" and in T2.6's stopped-song list, so every excluded or
missing unit shows its class and key.

### Fill rules from the shared and plan notes, placed in the shell

- T1.4 rule (a) row: the threshold cell shows "floor(0.05 x N) of N tools cells that reached the model" with N
  (deviation 002, 002-5).
- T1.4 rule (c) row: the value is computed on the complete-pair set (002-2); T1.5's "USD per accepted cell" row shows
  the all-cell figure, labelled "all cells, not the rule (c) set".
- T1.3 sensitivity row: counts class 3 and class 7 cells as not accepted; classes 4-6 stay out and are listed (002-3).
- T2.3 columns follow 002-4; the wall time column holds "mean; median (min to max)".
- Every "Holds?" cell is judged on the unrounded value (002-7); shown values follow shared §1.1.
- Withdrawn or unconfirmed rules are shown as 002-1 says, beside the rule where the withdrawer was exposed or silent.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| T-1 | major | fixed | §1 T-1: header lines for the plan, deviations 001 and 002, later deviations, this note and the shared rules |
| T-8 | minor | fixed | §1 T-8: key, attempt and class per operational, excluded and missing unit |

T-2..T-7 are disposed in `lanes/t1-t2-analysis-plan-deviation-002.md`; X-1, X-2 and X-4 in
`lanes/exploratory-closeouts-deviation-001.md`; all are applied here.
Counts in this note: 2 findings (1 major, 1 minor); 2 fixed; 0 deferred; 0 rejected.
