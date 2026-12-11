# RP-207 closeout shells, note 002: fixes to non-writer check 001, before any slot was filled

Date: 2026-12-10 (EST), about 22:40, written before any slot of any shell was filled and before T6. Doc-only research
record.

- Applies to: `lanes/exploratory-closeouts-deviation-001.md` at commit 13aa29726, git-blob sha256
  009227f4e1b5e9f42bb2f8f26275bd5d5e924bf7616d833ef4e7e5d75d8b1c3a (unchanged at the time of writing), and through it to
  `lanes/exploratory-closeouts.md` at blob 20a18cc9cb68267c1b2664a47fd16fa2faab9816403c5ca4bb0b16598b54950d.
- Findings from: `lanes/check-shell-fixes-001.md` at commit 63619cf77, git-blob sha256
  bde6c25d6cd112546d9066f793c68d6df55cbafaf3cea531f1a44785eeec1326: M-1 (major) and the minor findings m-1, m-3 and m-8,
  which belong to the shared rules. m-2, m-5 and m-7 are fixed in `rp-031/fill-record-deviation-002.md`, m-6 in
  `lanes/p1-scale-reference-fields-deviation-002.md`, m-4 in `lanes/t1-t2-analysis-plan-deviation-003.md` and
  `lanes/t1-t2-reports-deviation-002.md`.
- Decision for M-1: the research lead's ruling, applied exactly as given (the settings list and the key rule below).
- Precedence: where this note and note 001 differ, this note governs. Note 001 §1 stays the one home of the shared rules;
  this note's §1 adds to it and is cited as "shared rules (note 001 §1 as amended by note 002 §1)". No shells file,
  registered text or frozen text is edited.
- Exposure statement: the author wrote none of the shells, the review, the 001 notes or check 001. The author did not
  open rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any lane log, room.log, `t1-report.md`, any
  run folder or output, and opened, listed or searched no held-out path. Files read: check 001, the five notes it checks,
  and, for exact wording only, rows T1-R7 and T1-R11 of `lanes/t1-t2-analysis-plan.md`, the T2 column line and the §4
  class line of `docs/lab/paper/v2/rp031-report.md`, and the field rows of `lanes/p1-scale-reference-fields.md` (no
  outcome in any). Git was used only for blob hashes, the clock and the last-change commit hash of each file; no git log
  subject was asked for. The session's opening context showed the subject lines of the five latest research/paper
  commits and the project runbook; neither holds a T1, T2, RP-031, P1 or closeout value (one subject says an earlier
  subject named a P1 not-run count, without the count). Nothing was built, run or sent; no token; 0 USD.

## 1. Additions to the shared rules

### 1.5 Settings of a segment and line-level values (M-1)

A **segment** is a run of a line's cells under one value of each setting listed below. The lead's named segments
(RR-1a and RR-1b, L2 seg1 to seg3, P1-a and P1-b, any other) are segments; a line whose listed settings change at some
cell without a named segment is split into segments at that cell. A cell belongs to the segment of its record attempt,
and its billed USD over all its attempts goes with it.

The settings a line's segments must share are exactly these five:

1. the binary sha256;
2. the model id;
3. the effort setting;
4. the protocol or driver version (if the lead's record names both a protocol version and a driver version, both must
   match);
5. the key.

The key **is** a setting. So a line that ran on key 3 and then on key 5 (the frozen-ring case of L-7) is reported per
segment only: it never gets one line-level mean or maximum.

Each value comes from a lead fact cited under shared rule §1.3. A value that is not known for a segment counts as
differing.

Rule, replacing the last sentence of the first paragraph under L-1 in note 001 ("A line-level mean or maximum over its
segments is allowed only when the segments share every setting.") and adding to L-4:

- If all segments of a line are equal on all five settings, L-4's mean billed USD per cell and max per cell are given
  once, for the whole line.
- If the segments differ on any of the five settings, or any value is unknown, L-4's mean and max are given per segment
  only, and the line's row reads "per segment (settings differ: <names of the differing or unknown settings>)". No
  line-level mean, median, maximum or rate is formed.
- In both cases a line keeps one heading and one id (L-7 "reported as one line"). Plain sums of counts and of billed and
  booked USD may be shown for the whole line, labelled "line total (sum of segments)"; the L-6 balance line is written for
  the whole line and, when the line is reported per segment, for each segment too.
- Other settings (for example max_tokens) are not in the list and do not by themselves split a line for L-4. A lane note
  that is stricter keeps its own rule: the P1 note forbids any mean, median or maximum across P1-a and P1-b, and that
  stays.

L-2 is tightened the same way: the O + P2 row is computed only when lane O and lane P2 are equal on all five settings.
Otherwise it reads "not computed (settings differ: <names>)" with both lanes' values shown.

### 1.6 One meaning of "reached the model" (m-1)

A cell (row, song) **reached the model** when the provider's usage counts in its wire log show input plus output tokens
above 0, summed over every request of every attempt of the cell. A request with no usage count counts as 0 tokens for
this test. A cell is counted once, however many attempts it had.

This one meaning applies in every shell and note: closeouts L-4, P1 P-2 (field 8), RP-031 R-4 (the "cells" row, as
changed in `rp-031/fill-record-deviation-002.md`), and T1 rules (a) and (c) (as changed in
`lanes/t1-t2-analysis-plan-deviation-003.md`). The earlier wording "at least one dispatched request" (classes 1, 6 and 7)
is replaced wherever it was used to define a denominator. It is the smaller of the two sets: a class 7 cell refused
before any answer, or a class 6 cell left uncertain with no usage count, is out of it. Each such cell is still counted in
its class and still listed.

### 1.7 Class 2 and "the stated fix" (m-3)

In the class 2 row of §1.2, "or after the stated fix" means: after a fix described in a dated note (a lead log or record
under §1.3 form 1, or a research or lead note) that names the cell's lane, the cause and the fix, and whose commit is
earlier than the start of the rerun attempt. A rerun on the lane's next approved key under the key rules needs no such
note.

If an attempt that sent nothing, or got only a zero-token refusal, was rerun on the same key and no such note exists,
class 2 does not apply: the first attempt is the record attempt, the later attempt is listed and never used, and the
cell is class 3 if that first attempt was a zero-token spend refusal, otherwise class 4 with the reason written "rerun
without a dated fix note (note 002 §1.7)". This note is the written ruling class 4 names.

### 1.8 Waiting steps and their deadline (m-8)

Every waiting step is due by **Fri 2026-12-11 06:00 EST or the T6 event, whichever comes first** (for step 2, also
before any wire log or result.json is opened). A step counts as done only if its commit time is before that deadline;
otherwise it is missed and its fallback applies, with no later choice.

| # | Step | Owner | Fallback if missed |
|---|---|---|---|
| 1 | RP-031 skeleton edit: X-3 headings, the T2b and T4b tables (with the T2b caption sentence of `rp-031/fill-record-deviation-002.md`), re-pin of the skeleton blob, recount to 324 | research lead | T2b and T4b go into a new section of the fill record; each copied table carries the label in its caption; the review sheet records the gap |
| 2 | R-4 field-name line: exact field name and frozen source file and line at 3190b5597 for each column | filler | the column reads "unknown (field not named before the fill)" |
| 3 | L-3 analysis file for each closeout lane: path, commit, git-blob sha256 | research lead | "no analysis file named before T6"; no result for that lane |
| 4 | RP-210 confirm or withdraw, each its own dated deviation (004 onward, since 003 is the review fix) with a first-line exposure statement | research lead | the rule stays as written, "b4 default, no ruling (not confirmed before T6)" |
| 5 | T1 and T2 shell header lines (T-1, with the lines added in `lanes/t1-t2-reports-deviation-002.md`) | filler | each missing header line reads "not pinned before the deadline"; RT-3 then checks against the texts and commits listed in `lanes/t1-t2-reports-deviation-002.md` §1 |

The checker of each fill records, for each step, its commit hash and commit time EST, read with git for that file only
(hash and time, no subject).

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| M-1 | major | fixed (research lead's ruling applied exactly) | §1.5: five settings, key is one; per segment whenever any differs or is unknown; L-1 sentence replaced; L-4 per segment; L-2 tightened |
| m-1 | minor | fixed | §1.6: one meaning, tokens above 0 over all attempts, used in every note |
| m-3 | minor | fixed | §1.7: dated note committed before the rerun, else class 2 does not apply |
| m-8 | minor | fixed | §1.8: one list of five steps, owners, deadline Fri 2026-12-11 06:00 EST or T6, whichever first, fallbacks |
| m-2 | minor | fixed elsewhere | `rp-031/fill-record-deviation-002.md` |
| m-4 | minor | fixed elsewhere | `lanes/t1-t2-analysis-plan-deviation-003.md`, `lanes/t1-t2-reports-deviation-002.md` |
| m-5 | minor | fixed elsewhere | `rp-031/fill-record-deviation-002.md` |
| m-6 | minor | fixed elsewhere | `lanes/p1-scale-reference-fields-deviation-002.md` |
| m-7 | minor | fixed elsewhere | `rp-031/fill-record-deviation-002.md` |

Counts in this note: 4 findings fixed here (1 major, 3 minor); 5 minor fixed in the other 002 and 003 notes; 0
deferred; 0 rejected.
