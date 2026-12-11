# How to read the RC1 reports (a guide for the owner)

Written 2026-12-11 (EST) by a research writer, outcome blind: it was written only from the empty report shells and
their fix notes. No result, run output or log was read. It explains the reports; it does not change any rule in them.
Where this guide and a cited file differ, the cited file governs.

The reports you will see on Friday:

- RP-031 and the paid supplement: `docs/lab/paper/v2/rp031-report-v2.md` (filled under
  `docs/lab/research-review-audit/rp-031/fill-record.md` and its deviations 001-003).
- The MIDI-lane studies T1 and T2: `docs/lab/research-review-audit/lanes/t1-t2-reports.md` (rules fixed in
  `lanes/t1-t2-analysis-plan.md` and its deviations 001-003, and `lanes/t1-t2-reports-deviation-001.md`, `-002.md`).
- The lane closeouts (frozen ring RR-1..RR-5, T1b, P3, lanes O, P2 and P5):
  `docs/lab/research-review-audit/lanes/exploratory-closeouts.md` and its deviations 001-003.
- P1 is not a closeout; its numbers appear only as a labelled scale reference
  (`lanes/p1-scale-reference-fields.md`).

Terms the reports and the paper drafts use without explaining them (lane, line, segment, S0, room and so on) are
defined once, in the glossary at the end of this guide (section 8). The other drafts link to it.

## 1. "Exploratory, not evidence": what it means and why

On 2026-12-09 you ruled that the RC1 freeze runs (RP-031 and its supplement) are **exploratory**; every other paid
line of the window carries the same label under its own protocol. Every table and
sentence in these reports carries that label (closeouts deviation 001, "X-3"; the table headings in
`rp031-report-v2.md`).

In plain words: the reports describe what happened, honestly and completely, but they do not prove anything.
Three reasons:

- **Development briefs.** The 30 RP-031 briefs were also used to tune the prompt kit (rp031-report-v2.md §9, item 6;
  Limitations L4 in `rc1-limitations-draft.md`). A test on material you tuned on can look better or worse than it
  would on new material.
- **One machine, one window.** All paid lines were designed to run on one Windows host, one key ring and one stretch
  of provider time (§9, item 7; Limitations L11). The provider can drift during that time, and the arms were set in a
  fixed order, so drift and arm are mixed up (§9, item 2; Limitations L6 and L7).
- **Decided after the plan was written.** Several lines were added after their parent line or the registered study
  started, and the key rule changed during the window (`surplus-options/README.md`; `CLAUDE.md`, "Paid key
  switching"; Limitations L1). A study meant to prove something fixes all of that in advance.

So: no claim grade moves, no RC1 result counts in any study's sample size, and RC1 is never mixed with the next study
(`exploratory-closeouts.md`, opening lines; `docs/lab/paper/candidate-studies.md`, "About RC1").

## 2. The seven row classes in everyday words

Every planned row (a "cell": one brief, one seed, one setting) ends in exactly one class. The single list is in
`lanes/exploratory-closeouts-deviation-001.md` §1.2; the reports use these names.

| Class | Name in the report | What it means |
|---|---|---|
| 1 | finished | The model answered and the run ended. It may have succeeded or failed; either way it is a real result. |
| 2 | operational (rerun) | The attempt sent nothing, or the provider refused to bill before doing any work, so the same row was run again on the lane's next approved key (or after a dated fix). This is "re-sent on another key". The rerun is the row; the first try is only listed. A row never ends in this class. |
| 3 | not run (funds) | The provider refused to bill on the lane's last approved key, so the row was never run. |
| 4 | not run (cap) | A spending cap, room check or written ruling stopped the row before anything was sent. |
| 5 | not run (time) | The Sat 2026-12-12 23:59 EST stop (or a lane's own stop) came first. |
| 6 | stopped mid-cell | The row started, then a cap or refusal stopped it, or it was left with no clear answer. It is never sent again, because resending could pay twice. |
| 7 | provider-side | The provider refused before answering, or the answer came from a model other than the pinned one. |

Two labels you may meet in the lists of attempts, which are never a row's final class:

- **"Operational pause"**: a lane stopped for a while, because the computer was restarted or the pause was planned.
  The lane's log gives the stop and resume times. Rows the lane could not reach before the Saturday stop because of
  the pause become class 5; rows never sent before the pause are simply sent later, as their first try.
- **"Cancelled (host reboot)"**: a row that was in progress when the computer restarted without warning. That try is
  booked at its worst-case cost ("booked, not billed"), never scored, and counted in the timing tables as a cancelled
  try. The row is run once more, as the same row (try 2), at the end of its lane, if the lane still has at least
  2.00 USD of room. Try 2 is the one that counts, and it gives the row its class. This is the one written case where a
  row that may have been sent is sent again.

Words you may also meet:

- **"Refused"** means the provider said no. A refusal before any work (zero tokens) is treated as a machine problem,
  not a result about the model; it is rerun on the next key (class 2) or, on the last key, becomes class 3
  (`exploratory-closeouts.md`, common rules). A row refused because a key hit its credit or usage limit is a machine
  problem too, not a failure of the study: it is run once more as the same row on the lane's next approved key, or at
  the end of the lane. A refusal after the model had already answered is never resent.
- **"Censored"** means a row that a cost cap stopped. Its true cost is "at least" the cap, not a known figure. It is
  reported as stopped, not as a failure of the arm, and is never rerun (`lanes/p2-check-key5-release.md`, section A3).
  If the cap refused it before anything was sent it is class 4; if the cap cut it short after sending it is class 6.
- A rate limit ("429") is only a pause. It never switches keys and is never a rerun. A computer restart is also a
  pause: it is logged as an operational pause and never switches keys.

Classes 3-7 are never mixed with class 1 (deviation 001 §1.2). No value is imputed. The one exception is RP-031's
pre-registered intention-to-treat (ITT) line, which scores cells in classes 3-7 as 0; it is always shown beside the
complete-case line (`rc1-methods-draft.md`, section 5). Each report gives a balance line: planned = finished + each
"not run" class + stopped mid-cell + provider-side, so nothing disappears quietly. A row cancelled by a restart is
counted once, under the class of its try 2.

## 3. Why lanes on different builds or keys are never averaged together

Lanes ran on the frozen build 3190b5597, the reserve build 8555d5e46 (T2), or the optimised build 65bcd68d7 (O, P2,
P5; P1 as its protocol allowed), with different settings, keys and spending pots. They are never pooled across
builds except the comparisons each lane's protocol defines (lane O's F vs O; the two halves of the production
batches), which are reported as cross-build contrasts (`rc1-methods-draft.md`, section 2; `exploratory-closeouts.md`,
common rules). Averaging lanes would be like averaging lap times from different cars on different tracks: the number
would look precise but mean nothing. So the reports never pool lanes, and compare them only where a lane's own
section allows it (lane O's F vs O, and the two halves of the production batches, descriptively). The one pooled
figure is a single labelled "O + P2 sensitivity row", counts and dollars only, and only when both lanes match on every
setting (deviation 001 "L-1", "L-2"; deviation 002).

## 4. Why a line that changed key is reported per segment

A "setting" here means one of five things: the program file (its sha256 fingerprint), the model, the effort level, the
protocol or driver version, and **the key** (`lanes/exploratory-closeouts-deviation-002.md`). The reports call each
stretch of a line that shares all five settings a segment. If a line ran part of its rows on key 3 and the rest on
key 5, those two segments differ on a setting, so the report gives the average and maximum cost **per segment** and
forms no whole-line average. The line keeps one name and one heading, and plain totals (counts, dollars) may be shown
as "line total (sum of segments)". If any setting of a segment is not known from a cited source, it counts as
different (deviation 003, n-1). A computer restart or other pause does not start a new segment: only a change of
program file, model, effort, driver or key does.

## 5. Medians and intervals

- **Median**: sort the values and take the middle one (with an even count, the average of the two middle ones). It is
  used for adherence and, where a report says so, for costs, because a few very expensive or failed rows cannot pull
  it far; the closeouts give the mean and the maximum cost per cell. A **range** is written
  "min to max" (deviation 001 §1.1, item 5).
- **Interval**: a band around an estimate that shows how unsure it is. T1 uses a 90% interval by a named method
  (Newcombe's method 10, with method 8 shown beside it); T2 uses a 90% bootstrap interval from 10,000 resamples with a
  fixed seed; RP-031's comparisons use a 95% bootstrap interval (`t1-t2-analysis-plan.md` T1-R5 and T2 rules;
  `rp031-report-v2.md` §5 and table T4 in §6). No interval is given for any median (deviation 001 §1.1 item 5; fill record
  deviation 001 "R-5").
- **Nothing is chosen after seeing the data.** The method, the confidence level, the seed, the rounding and the
  decision thresholds were all written down and fingerprinted before any result was opened
  (`t1-t2-analysis-plan.md`, status line; `rp031-report-v2.md` §5, "Pre-analysis rulings"). If you pick the method
  after looking, you can nearly always find one that tells the story you hoped for. Decisions use the unrounded
  value (deviation 001 §1.1, item 1).
- A wide interval that includes zero means "not distinguishable with this many rows". It never means "no difference"
  (`rp031-report-v2.md` §1).

## 6. What the reports will and will not claim

They **will** give: counts per class, what was spent (billed dollars from the provider's logs, with the "booked"
worst-case figure beside it and labelled), times in EST, every pause with its reason and its stop and resume times in
EST (cost alarms and operational pauses such as a computer restart), every row cancelled by a restart and its rerun
at the end of its lane, the pre-written verdict sentences exactly as worded in the
plans (for example T1's "the validator tool loop pays at limit 6 on this task" or "limit 6 still binding",
`t1-t2-analysis-plan.md` T1-R10), and every exclusion with its reason.

They **will not** say: "better", "improved", "caused" or any judgement of musical quality; anything about listening
(no one listened; `rp031-report-v2.md` §9, item 8); anything about the sealed holdout; any rate pooled across lanes;
or "the model can" or "cannot" (`exploratory-closeouts.md`, common forbidden wording). RP-031 runs its registered
tests exactly as registered, but reports them as exploratory, and they move no claim grade (`rp031-report-v2.md` §1).
The closeouts are process facts only, with no musical measure at all.

## 7. Where firmer claims could come from: the 400 USD study

RC1's job is to supply design inputs for the next study: whether the machinery works, cost per row, and how much
results vary (`docs/lab/paper/candidate-studies.md`, "About RC1"). That next study, capped at 400 USD, is planned as
a pre-specified exploratory study; a firmer claim would need the new owner decision described below, because a claim
of that kind needs its plan, sample size and tests fixed before any data exists.

One caution: as written today it is **not** confirmatory. Your decision of 2026-12-09 ("Exploratory, dev briefs")
plans it as a pre-specified exploratory study on development briefs, with no withheld set and no confirmatory claim
(`candidate-studies.md`, owner decision entry; `docs/lab/engineering/steer.md`, "Decided directions"). A confirmatory
claim would need a new decision from you and a protocol frozen by fingerprint before the first paid call (the earlier
confirmatory rules in `candidate-studies.md` §1, now superseded, asked for at least 60 fresh briefs). Until then, treat every Friday number as a pointer
for planning, not as a finding.

## 8. Glossary

This is the one home of these definitions. `rc1-methods-draft.md`, `rc1-limitations-draft.md`,
`rc1-related-work-draft.md` and `rc1-introduction-draft.md` link here instead of restating them. Where a definition
here and a cited rule file differ, the rule file governs.

- **Attempt 2.** The second try of the same cell (same brief, seed, settings and position in its list). It follows a
  zero-token or spend refusal, or a cancellation by a host reboot; attempt 1 is kept and listed.
- **Batch M3.** A MIDI batch run earlier on the frozen build, 20 briefs of the M-batch list at seed labels 4 and 5;
  lane O uses it as its F arm, as already recorded, with no new spend (`agents-1210b/b95/o-plan.md`, section 1).
- **Booked and billed.** Booked USD is the worst case reserved before a send; billed USD is what the provider's logs
  show was charged. Billed is the figure; booked is shown beside it. "Booked, not billed" marks an attempt whose worst
  case was reserved but that is not counted as a charge, for example one cancelled by a host reboot.
- **C.** The ceiling a send may reach: C = S + min(W, room). The "C-formula check" refuses a row whose C would pass
  its cap (`rc1-methods-draft.md`, section 6).
- **"Cancelled (host reboot)".** The record of an attempt that was in flight when the host restarted without warning.
  It is booked at its worst case, never scored, counted in the timing tables' timeout and cancel counts and in their
  denominators, and is never a cell's final class. The cell reruns once as attempt 2 at the end of its lane, under
  the lane's 2.00 USD floor, and attempt 2 is its record attempt.
- **Cell (also "row").** One brief, one seed, one setting: the unit every count and class refers to.
- **Censored.** A row a cost cap stopped; its cost is "at least" the cap. Class 4 if refused before dispatch, class 6
  if cut after dispatch (`lanes/p2-check-key5-release.md`, section A3).
- **E63 rule.** The brief-adherence rule: the attributes a brief states are checked on the realised notes, not on the
  plan's declarations (attribute list `scripts/experiments/prompt_attributes.json`).
- **ENDED mark.** A lane's logged end line, for example "P2 ENDED" with S0, the final S and the spend; the next lane on
  that key may start only after it.
- **Frozen ring.** The frozen-build paid lines (RR-1..RR-5, T1b, P3), run one at a time on key 3, and on key 5 only
  after its logged release.
- **Hodges-Lehmann shift.** The median of the paired differences, used as the size of a paired shift beside a Wilcoxon
  test.
- **Holm family.** A set of tests corrected together for multiplicity by Holm's method; RP-031's family is its three
  registered one-sided tests (C vs A, C vs B, C vs D).
- **ITT (intention to treat).** Every planned cell counts in its arm. No value is imputed. The one exception is
  RP-031's pre-registered intention-to-treat (ITT) line, which scores cells in classes 3-7 as 0; it is always shown
  beside the complete-case line.
- **k\*.** The role-turn setting for the optimised-build half of the production batches: 8 if T2's turns contrast is
  positive and 4 otherwise, and 4 until T2 is analysed (`midi-lane-studies-protocol.md`, sections 3 and 4).
- **Lane.** A paid pot with its own key and cap: the frozen ring, the MIDI lane, O, P1, P2, P5.
- **Line.** One run under one protocol inside a lane, for example RR-1, T1b L3 or P3 seed 33. A line keeps one id
  even when it is reported per segment.
- **M-batch list.** The lead's list of 20 original MIDI-lane briefs, recorded with its sha256 in
  `midi-lane-studies-protocol.md`, amendment A3; T2 uses its first 12, lane O all 20.
- **MDE (minimum detectable effect).** The smallest true difference the registered test would have a stated chance of
  detecting at the achieved n.
- **MGL.** The product's text score language: the checked plan a model writes and the engines turn into notes.
- **Newcombe methods 8 and 10.** Two published ways of computing an interval for a difference of paired proportions.
  The registered method is named per line: RP-031 keeps method 8 as printed by the frozen code; T1 and T1b use
  method 10 (T1 shows method 8 beside it).
- **Operational pause.** A logged stop of a lane for a host reboot or a planned pause, with stop and resume times per
  lane. It never switches keys and never starts a new segment. Planned cells never sent before it run later as
  ordinary attempt-1 cells.
- **Per-protocol (complete-case).** The figure over cells that reached a model outcome only; it is always shown beside
  RP-031's ITT line.
- **Reached the model.** Input plus output tokens above 0, summed over every request of every attempt of the cell.
- **Record attempt.** The attempt whose class is the cell's class: the first attempt that produced model output, else
  the last attempt; for a cell cancelled by a host reboot, attempt 2.
- **Room.** What a line may still spend at the moment of a send: S0 + line cap - S. Under the 2.00 USD floor (P1,
  adopted for P2, and for reboot reruns) a row is sent only while room is at least 2.00 USD.
- **S.** The share's spent value read just before a send. **S0** is that value logged just before the line's first
  send.
- **Segment.** A stretch of one line whose rows share five settings: binary sha256, model id, effort, protocol or
  driver version, and key. Segments split only on a change of binary, model, effort, driver or key.
- **T6.** The outcome-release point named by the research lead and the PM; no result is read before it.
- **W.** A row's or line's worst case from `--dry-run yes`, logged before the send.

## Consistency fixes (2026-12-11)

From `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only, no rule changed.

- G-1: section 3 now states the builds as one sentence: frozen 3190b5597, reserve 8555d5e46 (T2), optimised 65bcd68d7
  (O, P2, P5; P1 as its protocol allowed); never pooled across builds except the cross-build contrasts each lane's
  protocol defines (F vs O; the production-batch halves).
- G-2: "never pool lanes, and compare them only where a lane's own section allows it".
- G-3: "Several lines were added after their parent line or the registered study started, and the key rule changed
  during the window"; one-host sentence says "were designed to run".
- G-4: censored rows cited to section A3 and mapped to class 4 (before dispatch) or class 6 (after dispatch).
- N-2 and N-3: section 4 heading "a line that changed key ... per segment"; "part" replaced by "segment"; lane and
  line defined in the glossary.
- N-6: P1 named as a scale reference, not a closeout.
- X-2: section 2 carries the shared ITT sentence ("No value is imputed. The one exception ...").
- C-1: median used for adherence and, where a report says so, for costs; closeouts give mean and maximum per cell.
- C-2: the ruling covers the RC1 freeze runs (RP-031 and its supplement); other lines carry the label under their own
  protocols.
- C-3: the 400 USD study is planned as a pre-specified exploratory study.
- D-5: section 1 reasons cite Limitations L1, L4, L6/L7 and L11.
- Section 4 of the check: one glossary (section 8) holds every undefined term; the other drafts link to it.
- Section 6 of the check (host reboots), stated as rules only: "operational pause" and "cancelled (host reboot)" in
  plain words beside the class table, with the class each becomes; spend refusals rerun once; a restart is a pause
  that never switches keys; pauses with reasons and EST times, and end-of-lane reruns, in the list of what reports
  give; a pause never starts a segment.
