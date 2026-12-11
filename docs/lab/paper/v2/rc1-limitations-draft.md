# RC1 exploratory runs: Limitations and threats to validity (draft, written before any result was read)

**Label: exploratory, not evidence.** This section belongs with `docs/lab/paper/v2/rc1-methods-draft.md`. It lists what
could make the RC1 numbers misleading, before any of those numbers has been read. It holds no result, no count of rows
run and no money spent. Every sentence about what the reports might show is conditional ("if the closeouts show ...").

Status: draft, research, 2026-12-11 EST, written on research/paper. Doc-only: nothing was built, run or sent; no token;
0 USD.

How to read the citations: each item ends with the committed files it rests on, as paths from the repository root.
"Section" means a heading inside that file. Terms such as lane, line, segment, cell, record attempt, room, ITT,
per-protocol, censored, operational pause and "cancelled (host reboot)" are defined once, in the glossary (section 8)
of `docs/lab/paper/v2/how-to-read-the-rc1-reports.md`. The operational rules (pauses, reboot-cancelled cells, spend
refusals, never-sent cells, the record attempt, segments and the ITT line) are stated only in
`docs/lab/paper/v2/rc1-operational-rules.md`; the items below cite it by section.

## 0. Exposure statement

- Not opened by the writer: `rulings-2026-12-10.md`, anything under `docs/lab/research-review-audit/steer13/`, any
  cells file, MidiGenesis-out, any lane log, room.log, `t1-report.md`, any run folder or output, any git log subject, and
  any held-out path (every search pruned it).
- Seen while reading the cited protocols, and not used here: the RR protocol quotes figures from earlier lines as
  design background (the T1 estimate and its interval in section 1, measured costs in section 3), and item 3 of
  section 9 of the RP-031 report shell states one stage 1 process fact about arm B. None is stated, used or summarised below.

## 1. How each item is set out

Each item gives: the source; what the limitation **can** affect; what it **cannot** affect; how to read it once the
reports are filled; and how a later confirmatory study would deal with it. As planned today the 400 USD study is
itself exploratory, on development briefs; a confirmatory study needs a new owner decision and a protocol frozen by
fingerprint before the first paid call (`docs/lab/paper/v2/how-to-read-the-rc1-reports.md`, section 7;
`docs/lab/paper/candidate-studies.md`, "About RC1" and the owner decision entry). "A confirmatory study" below means
such a study, if the owner ever orders one.

## 2. Limitations and threats

### L1. Exploratory status and multiplicity

- **Source.** Owner ruling of 2026-12-09 (`docs/lab/paper/v2/rp031-report-v2.md`, section 1);
  `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, opening lines and common rules;
  `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`; `docs/lab/research-review-audit/surplus-options/README.md`
  (P2 and P3 added after their parent line or the registered study started);
  `docs/lab/research-review-audit/rr-replication-protocol.md`, section 4 ("Disclosure": RR samples added after the
  registered study).
- **Can affect.** How much any single figure can be trusted. RP-031 runs one registered Holm family of three one-sided
  tests. Beside it sit T1, T1b, T2, RR-1..RR-5, P3, O and P2, each with its own rules, verdict sentences and sensitivity
  rows. No error control spans these lanes. With this many contrasts, some will cross a threshold by chance alone.
  Several lines were added after their parent line or the registered study started, and the key rule changed during
  the window (`surplus-options/README.md`; `CLAUDE.md`, "Paid key switching").
- **Cannot affect.** The process facts (row classes, billed spend, times, key events): these are counts and log values,
  not tests. Nor does it change the rules inside each lane, which were fixed before that lane's results were opened.
- **Reading.** If the reports show a contrast that meets its threshold, it is a pointer for planning, labelled
  "Exploratory, not evidence: ". If a contrast does not meet it, that means "not distinguishable at this n", never "no
  difference". No figure moves a claim grade, and none counts in any study's n.
- **Confirmatory study.** One primary outcome and a small fixed test family, chosen from RC1's pointers and frozen
  before any send; every other analysis labelled secondary; no lines added after the first send.

### L2. One provider, one model, fixed effort settings

- **Source.** `docs/lab/research-review-audit/rr-replication-protocol.md`, section 4 ("the one-model, one-effort,
  one-brief-set scope"); `docs/lab/paper/v2/rp031-report-v2.md`, section 2 (model pinned, `--effort medium`) and section 9
  items 5 and 10 (pin without a live `connect` selection; Qwen stratum not run); `docs/lab/research-review-audit/t1b-protocol.md`,
  sections 1-6 (medium lines, high replicate not a decision rule); `docs/lab/research-review-audit/midi-lane-studies-protocol.md`,
  sections 2 and 3 (T1 at medium, T2 aisong at high); `docs/lab/research-review-audit/surplus-options/p1-midi-production.md`
  (P1 at high).
- **Can affect.** Generality. Every paid line uses one pinned Claude model, `claude-opus-5-5`, from one provider. Each
  line runs at one effort level, and the levels differ between lines (medium for RP-031, RR, T1 and the main T1b lines;
  high for T2, P1 and the T1b replicate). A difference between arms may hold only for this model, at this effort, in this
  provider window. The local Qwen route is not measured in this release.
- **Cannot affect.** Within-line comparisons that share the model and effort, which is every registered contrast. The
  served-model check (row class 7, "answered by a model other than the pinned one") keeps a mismatched answer out of
  class 1.
- **Reading.** If a contrast differs between a medium line and a high line, that is not an effort effect: the lines
  also differ in task, build and brief set. The T1b high pairs are a replicate only. Nothing may be said about other
  models or about Claude in general.
- **Confirmatory study.** Name the model and effort as fixed scope in the title and claims, or add a second model or
  effort as a pre-registered factor, crossed within briefs, with its own power estimate.

### L3. Metrics as guards; no listening study; no human raters

- **Source.** `docs/lab/engineering/steer.md` (RP-031 entry: "No human participants, listening study, subjective
  ratings or musical preference claims"); `docs/lab/paper/findings-backlog.md` (scope line "no human participants,
  listening or ratings"); `docs/lab/paper/v2/rp031-report-v2.md`, section 9 items 8 and 11;
  `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, header and section 3 (listening optional, owner only);
  `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, common rules (no musical metric in a closeout).
- **Can affect.** Any reading of the outcomes as musical quality. RP-031's outcome is brief adherence: a rule applied to
  realised notes, which checks the attributes the checker can verify, not whether a song is good. On the frozen build
  the key verdict can pass C major on empty or flat notes (section 9 item 11); a sensitivity row (T3b) recounts those
  cells. T1's outcome is acceptance (`status == "ok"`), T2's is role-loop failure: both are process outcomes. Offline
  diagnostics are guards that catch broken output, not scores. By owner decision there were no human participants and
  no raters; the owner's own optional blind A/B, if done, is outside these reports.
- **Cannot affect.** Process facts: validity, acceptance, failure codes, cost, time and row classes are what they are,
  whatever the music sounds like.
- **Reading.** If arm C shows higher adherence, the claim is "follows more of the brief's checkable attributes on this
  rule", never "better music". If the T3b recount differs from the primary, the gap is the size of the empty-notes
  problem in that arm.
- **Confirmatory study.** Keep the same rule as a declared construct with its known gaps fixed in code first, and
  validate the attribute checks against an independent reference on fixtures. Any quality claim would need a separate
  listener study, which the current owner decision excludes.

### L4. Briefs written by the project

- **Source.** `docs/lab/paper/v2/rp031-report-v2.md`, section 2 (briefs P001-P030 of
  `docs/lab/engineering/protocol/prompts/tuning.json`; verdicts from `scripts/experiments/prompt_attributes.json`) and
  section 9 item 6; `docs/lab/research-review-audit/midi-lane-studies-protocol.md`, section 1 and amendment A3 (T2 uses
  the lead's M-batch list, original genre, key, tempo, instrumentation and form texts);
  `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, A1-A3 (P2 briefs from an isolated writer, with a
  no-overlap check); `docs/lab/research-review-audit/surplus-options/p1-midi-production.md` (P1 briefs by an isolated
  writer or the owner).
- **Can affect.** Every brief set was written inside the project, and the 30 RP-031 briefs also tuned the prompt kit.
  The same team wrote the briefs, the attribute lists and the checker. Briefs may therefore favour attributes the
  product handles and the checker can see. Tuning on these briefs may push adherence up or down against untuned
  briefs. RP-031, RR, P3, T1 and T1b share one set of 30 briefs, so their results are not independent samples of briefs.
- **Cannot affect.** The internal comparison between arms on the same briefs, as far as all arms see the same texts.
  Nor does it touch the process facts.
- **Reading.** If arm differences are large on some briefs and absent on others, the per-brief table (T7) shows it;
  that pattern belongs to these 30 briefs, not to briefs in general.
- **Confirmatory study.** Fresh briefs written by a writer isolated from the prompt kit and the checker, fixed and
  hashed before the first send, with a no-overlap check against every earlier pool (the superseded confirmatory rules
  asked for at least 60, `docs/lab/paper/candidate-studies.md`, section 1).

### L5. Builds differ across lanes; keys differ across and within lanes

- **Source.** `docs/lab/paper/v2/rc1-methods-draft.md`, sections 2 and 3, and section 5 (the per-segment rule, with
  its sources in notes 002 and 003); `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md` and
  `p1-scale-reference-fields-deviation-002.md` (P1-a and P1-b differ in max_tokens);
  `CLAUDE.md`, "Paid key switching".
- **Can affect.** Lanes were designed to run on the frozen build 3190b5597, the reserve build 8555d5e46, the optimised
  build 65bcd68d7 and, for P1, a build the P1 field list, fixed during the line, labels "65bcd68d7 + p1-stream patch"; the optimised half of the MIDI production batches takes its
  build from its batch records. Settings, keys and spending pots differ too. A difference between lanes mixes build,
  settings, key, brief set and time. A lane whose rows ran on two keys has two segments, and the key may stand in for
  time of day, account state or rate limits. Lane O's F vs O contrast and the production-batch halves compare builds
  by design; a difference there also mixes build with settings, time and key, and F was run earlier than O.
- **Cannot affect.** Comparisons inside one segment. The rules forbid cross-lane comparisons, apart from those a lane's
  own section allows and the one labelled O + P2 sensitivity row (counts and USD only, and only when the five settings
  agree).
- **Reading.** If a lane is reported per segment, no line-level mean or maximum exists for it, and none may be formed
  by hand. If two segments differ, the difference is not attributable to the key alone. Costs from unfrozen builds are
  not frozen-build costs.
- **Confirmatory study.** One frozen build for every arm, one key or a key assigned at random to rows, and every
  setting fixed by fingerprint before the first send.

### L6. Funds-driven truncation, censored rows and the missing-at-random question

- **Source.** `docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md`, section 1.2 (classes 3-6)
  and L-6 (balance line); `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, A2-A3 (the 2.00 USD floor;
  censored rows never rerun, incomplete pairs excluded); `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`,
  section 5, and `t1-t2-analysis-plan-deviation-002.md` (T1 pairs excluded, T2 blocks incomplete);
  `docs/lab/research-review-audit/rp-031/fill-record-deviation-001.md`, R-2; `docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`,
  section 4 ("cap priority for O").
- **Can affect.** Rows that were never run or were cut short: not run (funds), not run (cap), not run (time), stopped
  mid-cell. These need not be spread at random. If such rows occur, the fixed order puts them late in the window, on the
  arms and lines that run last (in RP-031 the C2 and variance blocks, then arm C, the first of the four compared arms in
  that order; fill-record deviation 001, R-2; in lane O, any O-min rows skipped for cap priority). A host reboot or
  other operational pause is another source of rows lost or moved late, and it is not random in time either: if a lane
  was paused, cells it could not reach before the hard stop are "not run (time)", and cells sent under
  `docs/lab/paper/v2/rc1-operational-rules.md` §2-§4 run out of planned order. Losses to a cap are also more likely for rows with high cost, which can go with long or hard briefs. So the rows that remain may not be a
  random sample of the rows planned: they are not "missing completely at random". If whether a row ran depends on its
  likely outcome (for example a costly route that also tends to fail or succeed more often), complete-pair figures are
  biased, and the direction cannot be known from the data alone. A censored row's cost is "at least" the cap, not a
  known value, so cost means for the affected arm run low against what uncut rows would have cost. A censored row is
  class 4 if the cap refused it before dispatch and class 6 if the cap cut it after dispatch (Methods section 5;
  `lanes/p2-check-key5-release.md`, section A3).
- **Cannot affect.** The balance line: planned n is always accounted for by class, so a loss cannot be hidden. Classes
  3-7 are never mixed with finished rows. Missing values and RP-031's ITT line: `docs/lab/paper/v2/rc1-operational-rules.md` §7 (see L7).
- **Reading.** If the closeouts show few or no rows in classes 3-6, this item is small. If they show many, and they
  cluster in one arm, one line or the end of the window, every complete-pair figure for that unit is read as "among the
  rows that ran", and the RP-031 ITT and per-protocol columns are compared to see how much the gap matters. If the T1 or
  T2 complete-pair counts are much smaller than planned, their intervals reflect the smaller n and the unknown
  selection.
- **Confirmatory study.** Fund every planned row in advance with a margin per arm (worst-case booking, not measured
  cost); randomise or interleave arm order so any stop falls evenly; pre-register the missing-data rule and a bounds
  analysis (all missing rows counted as failures, then as successes) beside the primary.

### L7. ITT zero-scoring and arm order

- **Source.** `docs/lab/paper/v2/rp031-report-v2.md`, section 5 step 9 (ITT counts a failed, uncertain or not-started
  cell as 0; per-protocol shown beside) and section 9 item 2 (blocks A+B, D, C, then C2 and the variance block);
  `docs/lab/research-review-audit/rp-031/fill-record-deviation-001.md`, R-2 (tables T2b and T4b disclose the zeros
  that are not model outcomes; ITT rule unchanged); `docs/lab/paper/v2/rp031-report-v2.md` section 8, D34 (arm C admitted
  on measured cost).
- **Can affect.** Under RP-031's registered ITT line (`docs/lab/paper/v2/rc1-operational-rules.md` §7), a cell lost to money, time or
  the provider scores the same 0 as a cell where the model failed. Arm C runs after A, B and D and was admitted on measured cost. With the registered direction "C
  greater", a non-model zero in arm C pulls C's ITT value down; one in A, B or D pulls that arm down instead. If late
  stops occur, the fixed order puts them on arm C first; in that case the net push would be against C, and only tables
  T2b and T4b show where any zeros fell. If the ring was paused, cells sent under `docs/lab/paper/v2/rc1-operational-rules.md` §2-§4 run out of planned
  order, so the arm order actually run can differ from the registered order, and which arm a late stop hits can shift
  with it. Fixed
  order also confounds arm with provider drift over the run.
- **Cannot affect.** The per-protocol column, which drops those cells, and the T2b and T4b tables, which count them
  apart. Nor does it touch the primary analyses of T1 or T2, where such cells are excluded or leave a block incomplete
  (T1's sensitivity row counts a last-key refusal as not accepted).
- **Reading.** If T2b and T4b show no non-model zeros, ITT and per-protocol differ only by model failures. If they show
  several, mostly in arm C, the ITT comparison for C is conservative and the per-protocol comparison (with L6's
  selection caveat) is shown beside it; neither replaces the registered result.
- **Confirmatory study.** Interleave arms within each brief in a randomised order, fund every cell in advance, and
  register separately how model failures and operational losses are scored.

### L8. Key switches and per-segment reporting

- **Source.** `CLAUDE.md`, "Paid key switching" (automatic switching for lines designed earlier; per-lane keys from
  2026-12-10 14:58 EST); `docs/lab/paper/v2/rc1-methods-draft.md`, section 5 (the per-segment rule, the paper's one
  copy); `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, Part B
  (key 5 released to the frozen ring only after O, P5 and P2 end).
- **Can affect.** The key rule changed during the window (the rule, not any line's run). A line that switched keys has
  rows before and after the switch; these were sent at different times and possibly under different account limits.
  Per-segment reporting stops these from being averaged, but it also leaves smaller groups, and a per-segment figure has
  fewer rows behind it. A pause is not one of the segment triggers of `docs/lab/paper/v2/rc1-operational-rules.md` §6: if a lane was
  paused, rows before and after the pause sit in one segment although they were sent at different times, and that time
  gap is not removed by per-segment reporting.
- **Cannot affect.** Plain counts and USD totals, which may be shown as "line total (sum of segments)". Nor does a key
  switch change the model, build or prompt of a row.
- **Reading.** If a line has one segment, its mean and maximum per cell are given once. If it has several, readers
  compare segments only descriptively, and a segment difference is not a key effect (time and order move with it).
- **Confirmatory study.** One key with enough funds for every row, checked before the first send; if a second key is
  unavoidable, switch only at a pre-set block boundary and record it as a planned stratum.

### L9. Client-side latency includes network time

- **Source.** `docs/lab/research-review-audit/agents-1210b/h1-staging/wall_ms-trace.md` (wall_ms of one wire result row
  is one non-streamed HTTP POST, client-side end to end, including DNS, a new TCP and TLS connection, a credential read
  and JSON work; not server time and not time to first token; same definition on 3190b5597, 8555d5e46 and 65bcd68d7);
  `docs/lab/research-review-audit/lanes/waiting-steps-2-5.md`, step 2 field table, and
  `waiting-steps-lead-confirmations.md` (the reports' wall time column runs from the first dispatch to the last result
  of the record attempt); `docs/lab/research-review-audit/agents-1210b/b95/o-plan.md`, section 4 (lane O beside the frozen
  ring); `docs/lab/paper/findings-backlog.md`, FB-060 (no per-call latency record in the earlier audit format).
- **Can affect.** Any time figure. Each request opens a new connection, so network and handshake time are inside every
  value. The per-cell wall time also spans local work, tool turns and any waits between requests. Times depend on the
  host, its network, provider load at that hour, and other lanes running on the same machine. They say nothing about the
  model's own speed. If a cell's wall time spans an operational pause, the pause sits inside the figure, because no time is
  subtracted (`docs/lab/paper/v2/rc1-operational-rules.md` §1). An attempt cancelled by a host reboot is counted as §2 of that file
  states, never as a time value.
- **Cannot affect.** Spend, row classes and every non-time outcome.
- **Reading.** If wall times differ between arms, the difference includes the number of requests per cell and the
  local work between them, not just model time. If times differ between segments or lanes, host contention and time of
  day are not separable from the arm.
- **Confirmatory study.** Record server-reported timing where the provider gives it, time to first token with
  streaming as a separate field, connection reuse fixed by design, and no other lane on the host during timed rows.

### L10. Reruns and zero-token refusals

- **Source.** `docs/lab/paper/v2/rc1-operational-rules.md` §2-§5 (reboot-cancelled cells, spend refusals, never-sent cells, the record attempt);
  `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, common rules (zero-token refusals are operational
  and their bookings corrected in reconciliation; a 429 is never a resend or a key switch);
  `docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md`, section 1.2 (record attempt for study
  failures: the first attempt with model output, else the last); `docs/lab/research-review-audit/lanes/review-closeout-shells.md`,
  T-7 (a class 6 first attempt stays the record; a later complete attempt is listed and never used). A later attempt
  exists only under a written rule; after an operational stop the record attempt is the one `docs/lab/paper/v2/rc1-operational-rules.md`
  §5 names.
- **Can affect.** A cell rerun under `docs/lab/paper/v2/rc1-operational-rules.md` §2 or §3 is sent later than planned, and possibly on
  another key, so it sits out of its planned order and in a different provider state. Such a rerun can follow an
  attempt that was already dispatched, so these are the cases where a cell can get a second chance at a model outcome;
  the attempt lists show every such cell beside its record attempt (same file, §5). A planned cell never sent before a
  pause is not a rerun (same file, §4). If refusals or reboot reruns cluster in one arm or period, those cells move in
  time together. Booked worst cases of refused or cancelled attempts inflate booked spend until reconciled; billed
  spend is the figure.
- **Cannot affect.** Model outcomes of finished cells (class 1) whose record attempt is their only attempt: no rule
  reruns them, so no such outcome can be replaced by a better one. Nor does a 429 pause change any row.
- **Reading.** If the closeouts list few operational attempts, this item is small. If they list many in one line, that
  line's order and time are less like the plan, and L8 and L9 apply more strongly. A gap between booked and billed USD
  can arise by design, because booked is a worst case; it is "unreconciled, under review" until closed, never 0.
- **Confirmatory study.** Pre-register the rerun rule and a cap on reruns per arm, keep reruns in the same block as the
  original, and report attempt counts per arm beside the outcome.

### L11. Replication limits: Windows-only runs of record

- **Source.** `CLAUDE.md`, "Platforms" (Windows x64 the only platform for runs of record; Linux and macOS development
  platforms); `docs/lab/paper/v2/rp031-report-v2.md`, section 9 item 7 (one host, one key ring, one provider window);
  `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`, section 1 (reproduction legs W, Linux and
  macOS, not run; origin labels; same project team always stated; a patched build is never called same-commit);
  `docs/lab/research-review-audit/rr-replication-protocol.md`, sections 1-4 (RR-1 repeats T1 on new seed labels only).
- **Can affect.** Every paid line was designed to run on one Windows machine. If that host was restarted during the
  window, each restart is disclosed as an operational pause (`docs/lab/paper/v2/rc1-operational-rules.md` §1), and the one host is then a source of interruptions as well as of timing. Offline parts (realisation,
  adherence, ranking) are meant to be deterministic, but this has not been shown on another host or platform for these
  runs. The paid parts cannot be replayed exactly: the provider's answers vary, and the provider window ends Sat
  2026-12-12 23:59 EST. RR-1 repeats T1 on fresh samples
  under new seed labels, later in the window, on the same host, model, briefs and team, so it tests whether the result
  repeats on the same setup, not independent replication.
- **Cannot affect.** The audit trail: every figure carries its build sha, binary sha256 and log line, so a reader can
  check what was run.
- **Reading.** If RR-1 states "T1 replicated", that means "repeated on new seed labels on the same setup". If the later
  reproduction legs run, their labels (`same-host`, `WSL host and toolchain change`, `independent (verified)` and so on)
  govern what may be said about the offline parts; until then, no cross-platform claim.
- **Confirmatory study.** Run the offline steps on a second platform from the same commit before the claim, publish the
  briefs, protocol and analysis code with hashes, and, where possible, have a team outside the project rerun the
  offline parts from the recorded plans.

## 3. What this section does not say

- No result, count of rows run, spend or time from any lane.
- No claim about musical quality, listeners or the sealed holdout.
- No rule change: where this section and a cited file differ, the cited file governs.

## Fixes applied

From `docs/lab/paper/v2/rc1-limitations-draft-check.md` (check of commit 735903a3d). Line numbers are those of this
file after the fixes.

| Check item | Severity | Where applied |
|---|---|---|
| 1. Exposure: RR protocol figures (T1 estimate and interval in section 1, costs in section 3) | Major | Lines 18-20 |
| 2. L1 source: RR cited to the RR protocol, section 4; README for P2 and P3 only | Minor | Lines 37-40 |
| 3. L5 tense: "were designed to run"; P1 build label from the P1 field list | Minor | Lines 124-125 |
| 4. L5 logic: F vs O and production-batch halves; lane-section exceptions | Major | Lines 128-132 |
| 5. L6 run order: C2 and variance blocks, then arm C (R-2) | Minor | Lines 149-150 |
| 6. L6 cost wording: low against uncut cost | Minor | Line 155 |
| 7. L7 logic: non-model zeros can fall in any arm; T2b and T4b show where | Major | Lines 176-178 |
| 8. L7 scope: primary analyses of T1 and T2; T1-R11 sensitivity row | Minor | Lines 180-181 |
| 9. L11: fresh samples under new seed labels, same setup | Minor | Lines 254-256 |
| 10. Pass items | Pass | No change |
| 11. L10: gap "can arise by design" | Minor | Lines 240-241 |

## Consistency fixes (2026-12-11)

From `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only, no rule changed.

- Glossary: undefined terms point to the one glossary, section 8 of `how-to-read-the-rc1-reports.md` (header).
- X-2: L6 and L7 carry the shared ITT sentence ("No value is imputed. The one exception ..."); L7 points to Methods
  section 5 as the one copy of the rule.
- C-6: L10's T-7 citation adds that a later attempt exists only under a written ruling and never replaces the record
  attempt.
- D-3: L5 and L8 cite Methods section 5 for the per-segment rule instead of restating it.
- L-1: L6's late-row sentence made conditional ("If such rows occur, the fixed order puts them ...").
- L-2: L7's arm C sentence made conditional ("if late stops occur ...; in that case the net push would be ...").
- L-3: L11 "was designed to run on one Windows machine"; "the provider window ends Sat 2026-12-12 23:59 EST".
- L-4: L8 "(the rule, not any line's run)". L1's added-lines sentence aligned with the reading guide (G-3).
- M-1: L5 "a build the P1 field list, fixed during the line, labels ...".
- G-4: L6 maps censored rows to class 4 (before dispatch) or class 6 (after dispatch), citing section A3.
- Section 6 of the check (host reboots), stated as rules only: L6 (a pause as a non-random source of rows lost or moved
  late), L7 (end-of-lane reruns and later attempt-1 sends can change the arm order run), L8 (a pause does not split a
  segment; rows on either side differ in time), L9 (wall time spanning a pause flagged or excluded; cancelled attempts
  in timeout and cancel counts and denominators), L10 (spend refusals and reboot-cancelled cells rerun once; a
  never-sent cell's later send is attempt 1, not a resend), L11 (any host restart disclosed as an operational pause).

## Consistency fixes round 2 (2026-12-11)

From the "Re-check" section of `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only. The
operational rules now have one home, `docs/lab/paper/v2/rc1-operational-rules.md`; where the check proposed other
wording for them, that file governs instead.

- R-N1, R-N2, R-N7: restated reboot, spend-refusal, rerun, pause and segment rules and both copies of the ITT sentence
  (L6, L7) replaced by pointers to the rules file (header, L6, L7, L8, L9, L10, L11).
- R-N1 (L9): the "flagged, or the pause is excluded" wording removed; the rules file subtracts no time for a pause.
- L10 (R-N1, R-N2, R-N4): the 2.00 USD floor, the "or at the end of the lane" restatement and the "never replaces the
  record attempt" wording removed; the T-7 citation now says a later attempt exists only under a written rule and that
  after an operational stop the record attempt is the one rules-file §5 names; "Cannot affect" narrowed to finished
  cells with a single attempt, since spend-refusal reruns (rules file §3) can follow a dispatched attempt.
