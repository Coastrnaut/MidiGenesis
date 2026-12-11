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

## 1. "Exploratory, not evidence": what it means and why

On 2026-12-09 you ruled that the runs on the release-candidate build (RC1) are **exploratory**. Every table and
sentence in these reports carries that label (closeouts deviation 001, "X-3"; the table headings in
`rp031-report-v2.md`).

In plain words: the reports describe what happened, honestly and completely, but they do not prove anything.
Three reasons:

- **Development briefs.** The 30 RP-031 briefs were also used to tune the prompt kit (rp031-report-v2.md §9, item 6).
  A test on material you tuned on can look better or worse than it would on new material.
- **One machine, one window.** All runs used one Windows host, one key ring and one stretch of provider time
  (§9, item 7). The provider can drift during that time, and the arms ran in a fixed order, so drift and arm are mixed
  up (§9, item 2).
- **Decided after the plan was written.** Several runs were added or changed while they ran (extra lanes, key rules).
  A study meant to prove something fixes all of that in advance.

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

Words you may also meet:

- **"Refused"** means the provider said no. A refusal before any work (zero tokens) is treated as a machine problem,
  not a result about the model; it is rerun on the next key (class 2) or, on the last key, becomes class 3
  (`exploratory-closeouts.md`, common rules). A refusal after the model had already answered is never resent.
- **"Censored"** means a row that a cost cap cut short. Its true cost is "at least" the cap, not a known figure. It is
  reported as stopped, not as a failure of the arm, and is never rerun (`lanes/p2-check-key5-release.md`, line 51).
- A rate limit ("429") is only a pause. It never switches keys and is never a rerun.

Classes 3-7 are never filled in with guesses and never mixed with class 1 (deviation 001 §1.2). Each report gives a
balance line: planned = finished + each "not run" class + stopped mid-cell + provider-side, so nothing disappears
quietly.

## 3. Why lanes on different builds or keys are never averaged together

Each lane ran a different build (the frozen build 3190b5597, or the unfrozen 8555d5e46 for T2), different settings,
a different key and a different spending pot. Averaging them would be like averaging lap times from different cars
on different tracks: the number would look precise but mean nothing. So the reports never pool or compare lanes
(`exploratory-closeouts.md`, common rules). The one exception is a single labelled "O + P2 sensitivity row", counts
and dollars only, and only when both lanes match on every setting (deviation 001 "L-1", "L-2"; deviation 002).

## 4. Why a lane that changed key is reported per part

A "setting" here means one of five things: the program file (its sha256 fingerprint), the model, the effort level, the
protocol or driver version, and **the key** (`lanes/exploratory-closeouts-deviation-002.md`). If a lane ran part of
its rows on key 3 and the rest on key 5, those two parts differ on a setting, so the report gives the average and
maximum cost **per part** and forms no whole-lane average. The lane keeps one name and one heading, and plain totals
(counts, dollars) may be shown as "line total (sum of segments)". If any setting of a part is not known from a cited
source, it counts as different (deviation 003, n-1).

## 5. Medians and intervals

- **Median**: sort the values and take the middle one (with an even count, the average of the two middle ones). It is
  used for costs and adherence because a few very expensive or failed rows cannot pull it far. A **range** is written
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
worst-case figure beside it and labelled), times in EST, the pre-written verdict sentences exactly as worded in the
plans (for example T1's "the validator tool loop pays at limit 6 on this task" or "limit 6 still binding",
`t1-t2-analysis-plan.md` T1-R10), and every exclusion with its reason.

They **will not** say: "better", "improved", "caused" or any judgement of musical quality; anything about listening
(no one listened; `rp031-report-v2.md` §9, item 8); anything about the sealed holdout; any rate pooled across lanes;
or "the model can" or "cannot" (`exploratory-closeouts.md`, common forbidden wording). RP-031 runs its registered
tests exactly as registered, but reports them as exploratory, and they move no claim grade (`rp031-report-v2.md` §1).
The closeouts are process facts only, with no musical measure at all.

## 7. Where firmer claims could come from: the 400 USD study

RC1's job is to supply design inputs for the next study: whether the machinery works, cost per row, and how much
results vary (`docs/lab/paper/candidate-studies.md`, "About RC1"). That next study, capped at 400 USD, is the only
planned place where a claim firmer than "exploratory" could be made, because a claim of that kind needs its plan,
sample size and tests fixed before any data exists.

One caution: as written today it is **not** confirmatory. Your decision of 2026-12-09 ("Exploratory, dev briefs")
plans it as a pre-specified exploratory study on development briefs, with no withheld set and no confirmatory claim
(`candidate-studies.md`, owner decision entry; `docs/lab/engineering/steer.md`, "Decided directions"). A confirmatory
claim would need a new decision from you and a protocol frozen by fingerprint before the first paid call (the earlier
confirmatory rules in `candidate-studies.md` §1, now superseded, asked for at least 60 fresh briefs). Until then, treat every Friday number as a pointer
for planning, not as a finding.
