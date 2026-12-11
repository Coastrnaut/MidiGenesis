# RC1 exploratory runs: Methods (draft, written before any result was read)

**Label: exploratory, not evidence.** Every lane described here is exploratory. None is an RC1 entry of record, none
moves a claim grade, and none is counted in the n of any registered study. This file describes what the lanes were
designed to do. It holds no number of rows actually run, no money actually spent and no result.

Status: draft, research, 2026-12-11 about 00:20 EST, written on research/paper at base commit 025e13ada. Doc-only:
nothing was built, run or sent; no token; 0 USD.

How to read the citations: each statement ends with the committed file it comes from, as a path from the repository
root. "Section" means a heading inside that file. Where a lane protocol is held by the lead outside the repository,
the statement cites the research file that records it.

## 0. Exposure statement

- Not opened by the author: `rulings-2026-12-10.md`, any cells file, any result.json, MidiGenesis-out, any lane log,
  room.log, `t1-report.md`, any run folder or output, and any held-out path (every search pruned it).
- Seen by the author, and not used here: some committed protocol texts quote figures from earlier lines as design
  background (for example the T1 interval that the RR protocol says RR-1 replicates, and dry-run worst cases logged
  before a send). While locating the MIDI-lane designs, the author also opened the first 40 lines of
  `docs/lab/research-review-audit/steer13/s2-midi-lane.md`, which reports process facts of early MIDI batches and T1.
  None of those figures is stated, used or summarised in this file. This draft is therefore outcome blind in its
  content; it is not fully outcome blind in its author's exposure, and a reader who needs a fully blind Methods text
  should have it re-checked by a writer who has not seen that file.

## 1. What the RC1 exploratory runs are

- The owner ruled on 2026-12-09 that the RC1 freeze runs are exploratory. That covers RP-031 stage 1 and the paid
  supplement (stage 2). (`docs/lab/paper/v2/rp031-report.md`, section 1)
- The other paid lines of the same window (the frozen ring, the MIDI lane, lane O, P1, P2, P5): each line was to run
  under its own protocol, fixed before its first send, with its own cap, order and label (README rule). The O and P5
  protocols are lead-owned; their shas are "lead to confirm" in the closeouts Protocols table. The P1 protocol file is
  headed as a draft until the owner approves the cap.
  (`docs/lab/research-review-audit/surplus-options/README.md`; `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, "Protocols";
  `docs/lab/research-review-audit/surplus-options/p1-midi-production.md`, header;
  `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, header)
- Results of every lane are read only after T6, the outcome-release point named by the research lead and the PM.
  Until then, only outcome-blind preparation is allowed.
  (`specs/rp-031-rc1-stage2-report/spec.md`, Context and FR-009; `docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md`, L-3)
- Hard stop for every paid line: Sat 2026-12-12 23:59 EST. Most lanes add an earlier last start of 22:30 EST (22:00 for
  T1 lines). (`docs/lab/paper/v2/rp031-report.md`, section 2; `docs/lab/research-review-audit/t1b-protocol.md`, section 7;
  `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 1)

## 2. Builds

| Build | What it is | Used by (as designed) | Source |
|---|---|---|---|
| Frozen 3190b5597 | the MG-769 freeze commit; release-folder manifest cddd8b152, 46 files, to be re-hashed (all 46 files) before each line | RP-031 stage 2 and supplement, T1, T1b, RR-1..RR-5, P3, frozen-build MIDI batches, lane O's F arm (recorded, no new spend) | `docs/lab/paper/v2/rp031-report.md` section 2; `docs/lab/research-review-audit/t1b-protocol.md` section 2; `docs/lab/research-review-audit/rr-replication-protocol.md` section 2; `docs/lab/research-review-audit/agents-1210b/b95/o-plan.md` section 1 |
| Reserve build 8555d5e46 | unfrozen build with the reserve-only options `--role-max-tokens`, `--role-tool-turns` and `--session-output-tokens`; defaults checked byte-identical when the options are absent | T2 | `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, amendments A4, A7 |
| Optimised build v2 65bcd68d7 | unfrozen optimised build | lane O (arms O and O-min), P2 (same commands as O), P5 | `docs/lab/research-review-audit/agents-1210b/b95/o-plan.md` section 1; `docs/lab/research-review-audit/surplus-options/p2-o-extension.md`; `docs/lab/research-review-audit/lanes/exploratory-closeouts.md` section 4 ("costs from the optimised build") |
| frozen 3190b5597 or optimised 65bcd68d7 (owner's pick) | either build, chosen by the owner | P1 | `docs/lab/research-review-audit/surplus-options/p1-midi-production.md` |
| Optimised-half production batches | build sha not named in any committed file; taken from the batch records at fill time | the optimised-build half of the MIDI production batches (role tokens 1500, turns k*) | `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 4 |

- P1's build: the P1 protocol allowed the frozen 3190b5597 or the optimised 65bcd68d7 at the owner's pick. The P1
  field list, fixed during the line, labels every P1 number "65bcd68d7 + p1-stream patch". Two committed files describe
  commit 0a05f7f21 as 65bcd68d7 plus a change that only adds "p1" as an allowed `--stream` lane name (a ledger folder
  and mutex name, not HTTP streaming). No committed file read here defines the patch or gives its binary sha256. The
  binary used is recorded in the lane's own records and is not restated here; the build of each segment is field 1,
  taken from the lead's run record. (`docs/lab/research-review-audit/surplus-options/p1-midi-production.md`;
  `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`;
  `docs/lab/research-review-audit/agents-1210b/h1-staging/wall_ms-trace.md`, "0a05f7f21";
  `docs/lab/research-review-audit/agents-1210b/h1-staging/rt-step-4f-wall_ms.md`, "0a05f7f21")

- Every output carries its build sha. Comparisons between builds are descriptive only, because the builds and settings
  differ. (`docs/lab/research-review-audit/midi-lane-studies-protocol.md`, sections 1 and 4)
- The P1 protocol let the owner pick the frozen or the optimised build; the P1 field list records the optimised build
  plus a patch as the build to label. (`docs/lab/research-review-audit/surplus-options/p1-midi-production.md`;
  `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`)
- Model on every Claude line: `claude-opus-5-5`, pinned by id, with no fallback to another model or to the offline
  route inside a Claude cell. (`docs/lab/paper/v2/rp031-report.md` section 2; `docs/lab/paper/v2/rp031-protocol.md`
  section 2; `docs/lab/research-review-audit/t1b-protocol.md` section 3)

## 3. Keys per lane (as designed)

- Per-lane keys (owner amendment 2026-12-10 14:58 EST): the frozen ring uses key 3, then key 5 only after its logged
  release; P1 uses key 4 only; O, P5 and P2 use key 5. A spend refusal on a lane's last key stops that lane, and the
  refused cell reruns only as the same cell on a later approved key. A 429 rate limit never switches keys.
  (`CLAUDE.md`, "Paid key switching"; `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, common rules)
- Key 5 reaches the frozen ring only after O, P5 and P2 have ended and been reconciled, shown by four facts the lead
  reports and research confirms. (`docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, Part B)
- Lines designed before the per-lane rule (RP-031, T1, T2, T1b and RR) were designed under the earlier automatic
  key-switching rule: a spend refusal moves to the next key and the refused cell reruns as the same cell. For the
  frozen ring the per-lane rule above then applied. (`docs/lab/research-review-audit/midi-lane-studies-protocol.md`,
  section 1; `docs/lab/paper/v2/rp031-protocol.md`, section 4; `docs/lab/research-review-audit/t1b-protocol.md`, section 4;
  `docs/lab/research-review-audit/rr-replication-protocol.md`, section 2; `CLAUDE.md`, "Paid key switching")

## 4. The lanes, as designed

### 4.1 RP-031 stage 2 and the paid evidence supplement

- **Question.** Does the product's plan-first song route (arm C) follow a brief's stated attributes better than simpler
  ways of asking the same model? (paraphrase of the arms and primary outcome in section 2 of
  `docs/lab/paper/v2/paid-supplement-draft.md`)
- **Arms.**
  - A: one-shot MGL plan, at most one repair.
  - B: plan with the two read-only MGL tools, at most one repair, `--tool-iterations 2` as registered.
  - C: the product's plan-first route (`aisong`: plan, approval, coordinator with role tools).
  - D: matched budget, k = 10 one-shot plans per brief, the best chosen offline by the product's own ranker, which
    never sees the attribute verdicts.
  - R: the offline engine-only reference A0, 0 USD, context only.
  (`docs/lab/paper/v2/paid-supplement-draft.md`, section 2; `docs/lab/paper/v2/rp031-report.md`, sections 2 and 5 steps 6-7)
- **Briefs.** P001-P030 of `docs/lab/engineering/protocol/prompts/tuning.json`, the development set used to tune the
  prompt kit; stage 1 used P001-P006, stage 2 the registered n = 30. (`docs/lab/paper/v2/rp031-report.md`, section 2)
- **Seeds.** One request seed per cell; each plan is realised offline at engine seeds 1-5 and the cell value is the
  mean over those seeds. Two extra blocks: C2 (a second arm C sample) and a variance block (arm A at seeds 2, 3, 4).
  (`docs/lab/paper/v2/rp031-report.md`, sections 2 and 5)
- **Outcome.** Brief adherence by the E63 rule on realised notes, not on the plan's declarations. A failed, uncertain or
  not-started cell counts 0 under intention to treat (ITT); per-protocol figures are shown beside it.
  (`docs/lab/paper/v2/rp031-report.md`, section 5 step 9)
- **Analysis.** A registered Holm family of three one-sided exact Wilcoxon tests (C vs A, C vs B, C vs D, alternative
  "C greater"), with Hodges-Lehmann shifts, bootstrap intervals and the achieved MDE; reported as exploratory. Paired
  proportion intervals keep Newcombe's method 8 as printed by the frozen code; method 10 never enters this report.
  (`docs/lab/paper/v2/rp031-report.md`, sections 1 and 5 steps 12-13; `specs/rp-031-rc1-stage2-report/spec.md`, Context and FR-006)
- **Cost and cap.** Stage 2's registered cap is `--cap 499.00` (ruling R5; the 500 USD share less a 1.00 USD margin). Arm C was admitted on
  measured cost rather than the per-cell worst case, so a brief could be stopped by the room rule or the cap.
  (`docs/lab/paper/v2/rp031-report.md`, sections 2 and 8, items D33-D34)
- **Pre-analysis rulings**, each committed before any adherence value was computed: plan refusal counts 0 under ITT and
  is never resent; arm B kept its registered limit; engine seeds 1-5; arm C's cell is its committed plan; undefined
  realised key gets a sensitivity row; truncated arm C role answers get a descriptive column.
  (`docs/lab/paper/v2/rp031-report.md`, section 5 "Pre-analysis rulings")
- **Fill.** The report is filled only after T6, slot by slot, each number with a trace row (released file, sha256,
  analysis step), and a non-writer review. (`specs/rp-031-rc1-stage2-report/spec.md`, FR-002 to FR-008;
  `docs/lab/research-review-audit/rp-031/fill-record.md`)

### 4.2 The frozen ring: RR-1..RR-5, T1b, P3

All three run on the frozen build, one paid run at a time, with MIDI batches allowed only between lines, never inside a
line. (`docs/lab/research-review-audit/rr-replication-protocol.md`, section 2; `docs/lab/research-review-audit/t1b-protocol.md`, section 3)

- **RR-1..RR-5 (post-RC1 replication supplement).** Owner cap 150.00 USD from the research share.
  (`docs/lab/research-review-audit/rr-replication-protocol.md`, sections 3 and 6)
  - RR-1 deliberately repeats the earlier T1 contrast (tools at 6 iterations vs direct) on new seed labels 31 and 32.
    Its only verdict is "T1 replicated" when the 90% lower bound is above 0, otherwise "not replicated".
  - RR-2..RR-5 add balanced, outcome-blind samples to every arm: RR-2 arm B (seeds 31, 32), RR-3 and RR-5 arm C
    (`aisong`, seed 1, fresh checkpoints), RR-4 arm D (seed labels 21-30, one more k = 10 draw).
  - Briefs: P001-P030 only. Arm samples are reported as sensitivity rows beside RC1's own, with no tests and no p
    values, and nothing joins the registered Holm family.
  (`docs/lab/research-review-audit/rr-replication-protocol.md`, sections 1-4 and amendment C2)
- **T1b (tool-iteration limit 6 vs 12).** Engineering share, study cap 120.00 USD. Six lines in a fixed order that
  alternates by seed half: medium effort at seeds 4 and 5 at both limits (L1-L4), and a high-effort replicate at seed 4
  (L5-L6). Pair = (prompt, seed, effort). Primary estimand: the paired difference in acceptance, 12 minus 6, over
  complete medium pairs, with a 90% paired Newcombe interval (method 10). Three frozen decision rules (limit no longer
  binding, not worse, cost) map to fixed verdict sentences. The high pairs are a replicate, never a decision rule.
  (`docs/lab/research-review-audit/t1b-protocol.md`, sections 1-6)
- **P3 (RR-6+).** Further RR replicates at new engine seeds 33, 34 and onward, one line per seed, until its own 60.00
  USD cap stops it; same commands and briefs as RR; reported as "RR-6+, added after RR started" and never pooled into
  RR's registered criterion. (`docs/lab/research-review-audit/surplus-options/p3-rr-more-seeds.md`)

### 4.3 The MIDI lane: T1, T2 and the production batches

- **T1 (bench tool budget, frozen build, engineering share).** Arms direct and tools (validator loop at 6 iterations),
  P001-P030, run as two seed halves (seed 2, then seed 3) that differ only in `--seeds`. Pair = (prompt, seed). Primary
  outcome: accepted cell, defined as `status == "ok"`. (`docs/lab/research-review-audit/midi-lane-studies-protocol.md`,
  section 2 and amendments A1-A2)
- **T2 (role answer length and turns, reserve build, reserve share).** A 2 x 2 design: role tokens 400 or 1500 by role
  turns 4 or 8, every song at the same session output total of 32768 tokens. Briefs: the first 12 MIDI-lane briefs
  (original texts, no artist or song names), seeds 1 and 2, giving 24 blocks of 4 songs. Order fixed in
  `docs/lab/research-review-audit/t2-order.txt`, shuffled within each block by `random.Random(20261209)`; one stream,
  one song at a time, whole blocks only. Primary outcome: role-loop failure rate per song. Only complete blocks enter
  the paired analysis; the binary's 100 USD reserve limit is the hard stop.
  (`docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 3 and amendments A3-A8)
- **Production batches.** About half of the MIDI songs were meant to run on each build if possible, alternating by
  brief over the same briefs and seeds, so a time stop leaves the halves balanced. Comparisons between the halves are
  descriptive only. (`docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 4)
- **Analysis plan.** T1 and T2 rules are pre-registered in `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`
  and its deviation notes 001-003; both are "MIDI lane exploratory, not evidence", never pooled with RC1, with each
  other or with any other lane.

### 4.4 Lane O (frozen F vs optimised O, and the O-min pilot)

- **Arms.** F: the frozen build's batch M3 as already recorded, no new spend. O: the optimised build with
  `--role-tool-turns 32`, 5 repairs and maximum tokens at the build's maximum. O-min: the same binary as O with
  `--role-tools off`. (`docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`, section 1)
- **Briefs and seeds.** The 20 briefs of the M-batch list, seed labels 4 and 5. O and O-min of one (brief, seed) run
  back to back, first position alternating by the order file (80 rows).
  (`docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`, section 1; `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 2)
- **Contrasts.** Two separate paired contrasts, never a three-way test and never pooled: F vs O (O's registered
  primary) and O vs O-min (a pilot, labelled "exploratory tools-off pilot on development briefs").
  (`docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`, section 1)
- **Cap and key.** Key 5 only; lane cap 300 USD, later 305 so that P5's 5.00 sub-cap sits inside it. Before each O-min
  row a cap-priority check keeps room for O; when it fails, the remaining O-min rows are skipped with the reason "cap
  priority for O". (`docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`, section 4;
  `docs/lab/research-review-audit/lanes/p5-check.md`, section 2; `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 2)

### 4.5 P5 (five-dollar cost pilot)

- **Purpose.** Per-song token and cost distributions as pricing input for the later 400 USD study only, with the caveat
  "costs from the optimised build, not frozen-build costs". Two arms, the tool-use route and without, in a fixed
  order from a committed order file, on development-fixture briefs. (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 4;
  `docs/lab/research-review-audit/lanes/p5-check.md`, section 1)
- **Cap and key.** 5.00 USD sub-cap inside O's 305, key 5 only, send ceiling S0 + 4.99; the MG-1101 probe's 0.01 USD
  is held unspent because no built binary has its entry point. First send only after O's ENDED mark.
  (`docs/lab/research-review-audit/lanes/p5-check.md`, sections 2 and 4)
- **Never.** No musical metric, no comparison of the two arms, no pooling, no use to tune prompts, tools, ceilings,
  repair rules or the endpoint. (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 4)

### 4.6 P2 (O extension)

- **Purpose.** More O vs O-min pairs under protocol O's exact commands and analysis; only the briefs are new.
  (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 5; `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`,
  A1-A3) The earlier draft `surplus-options/p2-o-extension.md` said "F vs O"; the closeouts section 5 forbids that
  wording (no F arm in P2).
- **Design as committed.** Up to 75 pairs in three batches of 25 new briefs from an isolated writer, seed 1, in a fixed
  order file; a brief no-overlap check against other pools. Line of 90.00 USD over S0 (60.00 plus batch 03). Key 5
  only, first send after P5's ENDED mark. There is no F arm in P2.
  (`docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, sections A1-A3;
  `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 5)
- **Reporting.** "O-ext, added after O started", apart from O and never pooled into O's primary; exactly one labelled
  pooled sensitivity row with O. (`docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, A3;
  `docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md`, L-1 and L-2)

### 4.7 P1 (MIDI production lane)

- **Purpose.** Complete songs as .mid for the owner's own use; not evidence and makes no claims. One song per brief,
  `aisong` at effort high, seed 1. Briefs are new and original, written by an isolated brief writer or the owner,
  imitation-checked, hashed and ordered before the first send, and taken from no tuning, holdout, RC1 or 400 USD pool.
  Cap 120.00 USD. (`docs/lab/research-review-audit/surplus-options/p1-midi-production.md`)
- **Key and segments.** Key 4 only, under the per-lane amendment (`CLAUDE.md`, "Paid key switching", 2026-12-10 14:58
  EST), which replaced the protocol's keys 3 and 4. Outside the design: the P1 field list, fixed during the line,
  records two segments, P1-a and P1-b, that differ in max_tokens; no rate, mean, median or maximum is ever formed
  across them. (`docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`;
  `docs/lab/research-review-audit/lanes/p1-scale-reference-fields-deviation-002.md`, M-1 applied)
- **Use.** P1 is not a closeout. Its numbers may be cited only as a labelled scale reference from a fixed field list,
  never to tune a design. (`docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`)

## 5. Shared rules for every lane

The one home of these rules is `docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md` section 1,
as amended by `exploratory-closeouts-deviation-002.md` section 1 and `exploratory-closeouts-deviation-003.md`.

- **Label.** Every filled table carries the caption "<lane or line id>, exploratory, not evidence", and every allowed
  sentence starts "Exploratory, not evidence: ". (note 001, X-3)
- **Seven row classes.** Every planned cell (row, song) falls in exactly one class, the class of its record attempt
  (the first attempt that produced model output, or else the last attempt):
  1. finished (rc 0, or rc 3 with a model failure code);
  2. operational (rerun), an attempt class only, never a cell's final class;
  3. not run (funds): zero-token spend refusal on the lane's last approved key, not rerun;
  4. not run (cap): refused before dispatch by a cap, room, share or C-formula check, a key-room floor, a reserve limit
     or a written ruling;
  5. not run (time): the hard stop or a lane time stop came first;
  6. stopped mid-cell: stopped after the first dispatch, or left uncertain; never resent;
  7. provider-side: refused before any answer, or answered by a model other than the pinned one.

  Classes 3-7 are never imputed, replaced or pooled with class 1. (note 001, section 1.2)
- **Balance line.** Each filled instance shows planned n = finished + not run (funds) + not run (cap) + not run (time) +
  stopped mid-cell + provider-side; a gap is written "unreconciled, under review", never 0. (note 001, L-6)
- **Rounding.** Decisions use unrounded values. Shown values: proportions and differences to 3 decimals, p values to 4,
  USD totals to 2, USD per cell to 4, S, C, W as logged to 6, counts whole, wall time in whole seconds, clock times in
  EST to the minute. Rounding is half away from zero; a value that rounds onto a threshold gets more decimals.
  (note 001, section 1.1)
- **Per-segment rule.** A segment shares five settings: binary sha256, model id, effort, protocol or driver version, and
  key. If all segments of a line agree on all five, line-level mean and maximum per cell are given once; if any
  differs or is unknown, they are given per segment only. A line keeps one id either way, and plain sums may be shown
  as "line total (sum of segments)". (note 002, section 1.5; note 003, n-1)
- **Reached the model.** A cell reached the model when input plus output tokens are above 0, summed over every request of
  every attempt. This is the denominator of mean USD per cell. (note 002, section 1.6; note 001, L-4)
- **Lead facts.** A value from the lead counts only with a path and line plus commit or sha256, or a word-for-word copy
  committed first; otherwise "unknown (lead: no checkable citation)". (note 001, section 1.3)
- **One pooled figure.** The only pooled figure in the closeouts is the O + P2 sensitivity row, counts and USD only,
  computed only when both lanes agree on the five settings. (note 001, L-1 and L-2; note 002, section 1.5)

## 6. Cost and funds rules

- **Per-line cap.** Each line or row sends with C = S + min(W, room), where S is the share's spent value read just
  before it and W is its `--dry-run yes` worst case; both are logged. A line stopped by its cap ends its study.
  (`docs/lab/research-review-audit/t1b-protocol.md`, section 4; `docs/lab/research-review-audit/rr-replication-protocol.md`,
  section 3; `docs/lab/research-review-audit/surplus-options/p1-midi-production.md`)
- **The $2 floor.** P1's funds rule, adopted for P2: room = S0 + line cap - S, C = S + min(W, room), and a row is sent
  only while room is at least 2.00 USD. A row refused under this floor is "not run (cap)", never an rc 3 or a failure.
  (`docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, A2; `docs/lab/research-review-audit/lanes/review-closeout-shells.md`,
  P-1; `docs/lab/research-review-audit/lanes/p1-scale-reference-fields-deviation-001.md`, field 10b)
- **Censored rows.** A row stopped by a cap is never rerun; it is reported as censored, not as an arm failure, and an
  incomplete pair is left out of the descriptive figures. (`docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, A3)
- **Not run (funds).** Units not reached for money are written "not run (funds)" (class 3) or "not run (cap)" (class 4)
  with the reason; nothing is skipped silently. In RP-031 these cells count 0 under the registered ITT rule but are
  shown apart from model failures in tables T2b and T4b. (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`,
  common rules; `docs/lab/research-review-audit/rp-031/fill-record-deviation-001.md`, R-2)
- **Spend figure.** Billed USD from the wire logs is the figure; booked USD is shown beside it, labelled. Gaps between a
  share and the ring are "unreconciled, under review", never zero. (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, common rules)
- **Tail alarms.** A cell or song above 6.00 USD pauses the lane after it until research writes GO; a pause is not a
  stop. T1-family lines also keep a 1.00 USD per-cell watcher that only logs. (`docs/lab/research-review-audit/t1b-protocol.md`,
  amendment B2; `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 1)
- **No resend.** An uncertain or dispatched-without-result request is never resent. A refusal before any token reruns as
  the same cell (attempt 2, own folder); a refusal after answered calls is never resent.
  (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, common rules; `docs/lab/paper/v2/rp031-protocol.md`, section 4)

## 7. What each closeout reports, and what it never claims

- **Reports.** Process facts only: line id, protocol, driver and wrapper shas, binary sha and re-hash, key and key
  events, start and end times and pauses, W, S and C, cells planned, sent and that reached the model, rc classes,
  refusals, billed and booked spend with mean and maximum per cell, tail alarms, truncated role answers, not-run units
  with reasons, and the balance line. (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, sections 1a, 2, 4, 5, 6)
- **Results live elsewhere.** A closeout names the registered analysis file for its lane instead of carrying results;
  if none was named before T6, it reports no result for that lane. (`docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md`, L-3)
- **Never claims.** No musical metric; no "better", "improved", "caused", "reduced failures by" or "the model
  can/cannot"; no quality judgement; no rate pooled across segments, lines or lanes; no comparison between lanes except
  those a lane's section allows; no reading of an rc 3 class as a model property; no counterfactual about other
  settings; no figure without a named log line and sha. (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`,
  common rules and per-lane "Forbidden")
- **Wording check.** Each filled section ends with a wording check (date, checker, result).
  (`specs/rp-207-exploratory-lane-closeout-reports/spec.md`, FR-010; `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`)

## 8. Offline follow-ups after T6 (0 USD)

Planned, outcome-blind protocols fixed before their runs, each exploratory and never pooled with RC1:
metamorphic residue (RP-213), seed sensitivity (RP-214), declared vs realised structure (RP-215), context-aware
regeneration (RP-216), N1/N3/N5 (RP-217), REAPER comparisons (RP-218), local Qwen and formats (RP-219), album
continuity (RP-220), symbolic checks (RP-221) and reproduction tracks (RP-222). Each has blockers named in its file.
(`docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md` through `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`, headers)

## 9. Limitations known in advance

1. **Exploratory only.** The owner ruled the RC1 runs exploratory; registered tests are reported, but not as
   confirmatory evidence, and no claim grade moves. A null result means "not distinguishable at this n", never
   equivalence. (`docs/lab/paper/v2/rp031-report.md`, sections 1 and 9 item 1)
2. **One model family.** Every paid line uses one pinned Claude model at fixed efforts; the RR protocol names the
   one-model, one-effort, one-brief-set scope. The Qwen stratum is not run in this release.
   (`docs/lab/research-review-audit/rr-replication-protocol.md`, section 4; `docs/lab/paper/v2/rp031-report.md`, section 9 item 10)
3. **No listening study.** Adherence is a rule on realised notes, not musical quality; no listening was done. Any
   listening is the owner's own optional blind A/B, outside these reports. (`docs/lab/paper/v2/rp031-report.md`,
   section 9 item 8; `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, header and section 3)
4. **Metrics as guards.** Offline diagnostics of kept plans are guards only, never quality judgements; closeouts carry no
   musical metric at all. (`docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 2;
   `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, common rules)
5. **Development briefs.** RP-031, RR, P3, T1 and T1b use the 30 tuning prompts, which tuned the prompt kit; this may
   bias adherence either way. (`docs/lab/paper/v2/rp031-report.md`, section 9 item 6)
6. **Order and drift.** Arms and lines run in fixed orders, so provider drift over time is confounded with arm or
   sample number. (`docs/lab/paper/v2/rp031-report.md`, section 9 item 2; `docs/lab/research-review-audit/rr-replication-protocol.md`, section 4)
7. **One host and one window.** One Windows machine, one key ring and one provider window. (`docs/lab/paper/v2/rp031-report.md`,
   section 9 item 7)
8. **Arm B measures its registered limit**, not tool use in general; arm C was admitted on measured cost.
   (`docs/lab/paper/v2/rp031-report.md`, section 9 items 3-4)
9. **Added lines.** RR, P2 and P3 were added after the registered study or after their parent line started; they are
   labelled so and reported beside, never inside, the original analysis. (`docs/lab/research-review-audit/surplus-options/README.md`)
10. **Lane contention.** Lane O was designed to run beside the frozen-ring lines (o-plan section 4); contention is a
    disclosed limit. (`docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`, section 4;
    `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 2)
11. **Unfrozen builds.** O, P2, P5 and T2 were designed for unfrozen builds; P1's protocol allowed either build (see
    section 2). T2 runs only if the optimised build was GO by Thu 2026-12-10 20:00 EST (midi protocol section 4).
    Costs from unfrozen builds are not frozen-build costs.
    (`docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, section 4; `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 3)

## Fixes applied

From `docs/lab/paper/v2/rc1-methods-draft-check.md`; line numbers are those of the checked file (28ab7a9d3).

- Check 1, line 30-32: "fixed before its first send" rewritten as the README rule; O and P5 "lead to confirm"; P1 draft
  header; `midi-lane-studies-protocol.md` header cited.
- Check 1, line 35: RP-207 citation replaced by `exploratory-closeouts-deviation-001.md` L-3.
- Check 1, line 55-56: `rp031-protocol.md` "section 4" changed to "section 2".
- Check 1, line 66-68: T1b and RR added; frozen-ring per-lane sentence and `CLAUDE.md` "Paid key switching" cited.
- Check 1, line 74-75: "Question" marked as a paraphrase of section 2.
- Check 1, line 181-182: P2 purpose cited to closeouts section 5 and `p2-check-key5-release.md` A1-A3; the earlier
  "F vs O" draft wording noted as forbidden.
- Check 1, line 196-197: P1 "Key 4 only" cited to the per-lane amendment, replacing the protocol's keys 3 and 4.
- Check 1, line 222: note 002 section 1.7 dropped; note 001 section 1.2 only.
- Check 2, line 44: "re-hashed 46 of 46" changed to "to be re-hashed (all 46 files)".
- Check 2, line 96: "ran under" changed to "registered cap is ... (ruling R5)".
- Check 2, line 198-199: P1 segments moved out of the design, as recorded by the field list fixed during the line.
- Check 2, line 313: lane contention reworded as design (o-plan section 4).
- Check 2, line 315: unfrozen builds reworded as design; P1 either build; T2 GO condition.
- Check 4, line 47: P1 row changed to "frozen 3190b5597 or optimised 65bcd68d7 (owner's pick)"; P1 build note added
  under the table (field-list label, 0a05f7f21 as described in `wall_ms-trace.md` and `rt-step-4f-wall_ms.md`, binary
  recorded in the lane's own records); optimised-half production batches row added (build sha not named in any
  committed file).
- Check 5, line 90: "(ITT)" added after "intention to treat".
- Not applied: check 3's optional heading labels (optional, not a fix).
