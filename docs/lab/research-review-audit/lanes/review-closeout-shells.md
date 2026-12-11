# Non-writer methods review of the report shells (before any number is filled)

Date: 2026-12-10 (EST). Reviewer: a research review agent that wrote none of the files reviewed. Doc-only.

Exposure statement: the reviewer did not open rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any
lane log, room.log, any run folder or run output, the T1 working note `t1-report.md`, or any held-out path. Nothing was
built, run or sent; no token; 0 USD. The only commands run were `git show` / `git log` / `sha256sum` on committed files
and the two counting commands the shells themselves give (they reproduce 288 empty cells in the RP-031 skeleton and the
placeholder counts 48 / 25 / 10 / 9 / 16 in the closeout shells, as recorded).

Files reviewed (git blobs at research/paper HEAD b80f959e5):

| File | Last commit | sha256 (git blob, prefix) |
|---|---|---|
| `specs/rp-031-rc1-stage2-report/` (spec, plan, research, data-model, status) | 9aeddb55b | - |
| `docs/lab/research-review-audit/rp-031/fill-record.md` | 9aeddb55b | - |
| `docs/lab/paper/v2/rp031-report.md` (the skeleton the fill record counts) | 80cbdef5a | 3f1b638f50cbd42c |
| `specs/rp-207-exploratory-lane-closeout-reports/` (spec, data-model, research, handoff, status) | 9aeddb55b and later | - |
| `lanes/exploratory-closeouts.md` | 9aeddb55b | - |
| `lanes/p1-scale-reference-fields.md` | 9aeddb55b | b1293e2edef4d507 |
| `lanes/t1-t2-reports.md`, `lanes/t1-t2-analysis-plan.md` | c37055734 | plan 75715233d34f50b0 |
| `lanes/t1-t2-analysis-plan-deviation-001.md` | 848405f37 | a0b3514750753e49 |

Severity: **major** = a number could be chosen, pooled or imputed after seeing data, or a slot has no fixed source or
statistic; **minor** = clarity, consistency or traceability gap that does not by itself let a result be chosen.
No finding is a blocker: every one can be fixed by a dated note before T6 without touching a registered or frozen text.

How to apply: every fix below is written as a dated pre-T6 note (for RP-031 in the fill record, for RP-207 in the shells
file header, for RP-210 as deviation 002 with its exposure statement). The skeleton `rp031-report.md` may get only the
caption edit of X-3, re-pinned and recounted under the spec's own edge case. Nothing here edits a registered text.

## 1. Findings that apply to all five shells

**X-1 (major) No rounding rule anywhere.** None of the shells says how many decimals a median, mean, difference,
interval bound, p value, USD amount, token count or time is shown with, or whether a decision rule is judged on the
rounded or the unrounded value. A filler could round a p value, a lower bound near -0.10 or a mean f near 0.30 to the
side that suits the result.
Fix: one rounding table, the same in all five reports, fixed now:
- every decision rule and every threshold (T1 rules (a)-(c), T2-R9/R10, the RP-031 Holm step) is judged on the
  unrounded tool output; the trace row keeps the full printed value;
- shown values: proportions, adherence, differences, f, interval and bootstrap bounds, HL shift and SD: 3 decimals;
  p values: 4 decimals, and "< 0.0001" below that; achieved MDE: 2 decimals; USD: 2 decimals, except S, C, W and study
  spend, which are copied at the 6 decimals the drivers log; token, call, row and cell counts: whole numbers (a median of
  whole numbers may end in .5); wall time: whole seconds; times: EST to the minute;
- rounding is half away from zero; a value that rounds to a threshold is still shown with its unrounded verdict.

**X-2 (major) Row classes are named differently in each shell and some are not defined.** RP-031 uses its §4 classes,
the closeouts use "not run (funds)" and "not run (budget)", P1 uses "not run (funds); binary cap refusal", and T1/T2 use
outcome / operational / missing. Not defined anywhere: the difference between "funds" and "budget"; a cell cut by the
Sat 23:59 EST hard stop, a quiet-window pause that ran past the stop, or a time stop; a spend refusal that comes after
some answered calls in the same cell (is it "provider refused" and excluded, or "budget or cap code mid-cell" and
missing?).
Fix: one class list, in plain words, used by every shell; each planned row or cell falls in exactly one class:
1. finished, model outcome (rc 0, or rc 3 with a model failure code): an outcome;
2. zero-token spend refusal, rerun as the same cell on the lane's next approved key: operational; the rerun is the cell;
3. zero-token spend refusal on the lane's last key, not rerun: **not run (funds)**;
4. refused before dispatch by a cap, room or dry-run rule (`--cap`, share check, C formula, key-room floor): **not run
   (cap)**;
5. not started because the hard stop or a time stop came first: **not run (time)**;
6. stopped mid-cell after answered calls (spend refusal or cap code): **stopped mid-cell**, never resent;
7. provider-refused before any answer, not rerun: **provider-refused**.
Classes 3-7 are never imputed and never pooled with class 1; each report says how its registered analysis treats each
class (RP-031: §2 below; T1/T2: §4 below; closeouts and P1: counts only).

**X-3 (major) The exploratory label is not on every caption.** RP-031: only T4's heading says "reported as exploratory";
T1, T2, T3, T3b, T5, T6, T7 and §7 do not (the §1 framing is far from a table copied on its own). Closeouts: each section
has one "Label:" line, but the field tables and the allowed sentences, which are what gets quoted, carry no label.
(T1/T2 and the P1 list are fine: the label is on every caption, or must travel with every number.)
Fix: RP-031: one dated pre-T6 edit of the skeleton adding "(exploratory, owner 2026-12-09; not confirmatory evidence)"
to each §6 heading and to §7, then re-pin the blob and recount (spec edge case "skeleton sha changes before T6").
Closeouts: each filled table gets a caption "<lane>, exploratory, not evidence", and each allowed sentence is written
with the prefix "Exploratory, not evidence: ".

**X-4 (major) Lead facts cited by "message time" cannot be re-traced.** RP-207 FR-007 and its data model allow a value
to cite "message time EST" instead of a file. A later non-writer cannot hash a chat message, so such a value is not
checkable and could be revised silently.
Fix: a lead fact counts only when it cites a lead log path and line at a named commit, or when the message is copied
word for word into `handoff.md` and committed before the value is used; the citation then names that commit.

**X-5 (minor) Counting commands need regex.** The fill record's recount (`awk` with `/^#/`, `/---/`, `/^ *$/`) and the
closeouts' placeholder count (`gsub(/\{[^}]*\}/...)`) need regex reading, against the owner's 2026-12-10 plain-English
rule. Both reproduce the recorded counts.
Fix: describe each count in words first ("count the empty cells of every result-table row, table by table"; "count the
`{` characters in each section"), and keep the command only as an optional check.

## 2. RP-031 fill record and skeleton

**R-1 (major) Partly realised cells have no rule.** Step 9 averages `share` "over the 5 engine seeds"; T2 says a cell
realises only when all 5 seeds give a song. If 1-4 seeds realise, the filler could average over the seeds that worked
or call the cell failed.
Fix: a cell with fewer than 5 realised seeds is failed (0 under ITT, dropped under PP), listed with its realised seeds
in T7 notes; no mean over fewer seeds is reported.

**R-2 (major) Not-run cells are counted as 0 beside model failures, and fall mostly on arm C.** Under the registered ITT
rule, cap-stopped, room-stopped, funds-stopped and hard-stop cells score 0, the same as a model failure. Blocks run A+B,
D, C, then C2 and the variance block, so stops at the end of the window fall on C first, which biases C vs A/B/D against
C. The rule is registered and stays, but the report has no fixed place that shows how many zeros are not outcomes.
Fix (no rule change): (a) T2's "not started" column is split in its notes by the X-2 classes 3-6 in fixed words; (b) the
T4 caption states, per comparison, the number of pairs where either arm is in classes 3-6; (c) the caption says those
zeros are "counted 0 by the registered ITT rule, not observed failures; the PP row is the only view without them"; no
other imputation or replacement.

**R-3 (major) No attempt rule for zero-token refusals and key-switch reruns.** §4 lists "usage refusal, nothing sent"
(ITT no) but nothing says which attempt is the cell when a cell is rerun as attempt 2 on another key, or what a spend
refusal after answered calls is. §3 and §4 have no key column, so a reader cannot see which cells ran on which key.
Fix: pre-T6 fill rule, the same as RP-210's 210-8: the first attempt that produced model output is the cell; earlier
zero-token attempts are class 2 (operational); a mid-cell stop is class 6 and counts as a failed cell under ITT at its
charged cost (as in limitation 4). Add a "key" column to the fill record's trace table (not to the skeleton) and fill it
for every §3 line and §4 attempt.

**R-4 (major) Several slots name a source type but not a field.** The inventory gives "wire logs per cell" for T1 and
§7, but not: whether "charged USD" is billed or booked; whether "cache tokens" is cache read, cache write or both;
whether "calls" counts retries; which field "repairs" is; whether arm D "per brief, k plans" is the sum over the 10 plans
or one plan; which attempt's times give "wall time".
Fix: add a "field" column to the fill record §2 for every result column: charged USD = billed USD from the wire log,
summed over the cell's requests (booked worst cases of zero-token refusals only in the §4 totals row, labelled "booked,
not billed"); cache tokens = read and write shown as "read / write"; calls = all dispatched requests including retries;
repairs = the route's repair-turn count field; arm D cost = sum over the k = 10 plans of the brief; wall time = first
dispatch to last result of the record attempt (R-3).

**R-5 (major) Medians are not defined and one interval is optional.** n = 30 is even and the medians of T1-T3, T5, T6
and §7 are not tied to a tool or a rule. Step 10 says "Optional interval for a median": whether to show it can be
decided after seeing the medians.
Fix: median of an even count = mean of the two middle values; range written "min to max"; computed by one named command
(or by hand with the rule above), recorded in the trace row. Decide the optional interval now: not reported (or
reported for every arm in T1-T3, never for some).

**R-6 (minor) Briefs with no stated e63 attribute.** `share` is null when no attribute is stated; the cell value is then
undefined, and ITT/PP give no rule. It is a property of the brief (same for every arm and seed), so it can be counted now
from `prompt_attributes.json` without any outcome.
Fix: count such briefs among P001-P030 now; they are left out of T3, T3b and T4 for every arm and listed; the T4 "n pairs"
shows it.

**R-7 (minor) Arm R row has empty slots that are not results.** T1's R row leaves tokens, calls, repairs, wall time and
the tool-call share empty; R sends no request. "Tools offered" for the tool-call column is not tied to a wire-log field.
Fix: pre-fill the R row "n/a (offline arm, sends no request)" now (counted filled); name the wire-log field that shows
tools offered.

**R-8 (minor) The review sample differs between spec and fill record.** The spec says "a sample of 10 other cells"; the
fill record says "every third filled T7 cell from P001" (about 100 cells).
Fix: keep the fill record's fixed rule and change the spec's wording to match, by a wording note.

**R-9 (minor) The method-8 pin guards no slot.** No skeleton table prints a Newcombe paired interval (T4 is Wilcoxon with
HL bootstrap), so FR-006's "every paired interval labelled method 8" has no target.
Fix: state in the fill record that no RP-031 slot uses the paired proportion interval and that the pin guards the frozen
code only; if any slot is later found to use it, name the slot.

**R-10 (minor) Stage 1 and stage 2 cells sit in one arm.** Arm C P001-P006 come from stage 1 (own cap, possibly another
key) and P007-P030 from stage 2. This is the registered design on one build, but the report does not show it per cell.
Fix: the trace table's stage and key columns (R-3) cover it; T7 notes mark "s1" for P001-P006 in every arm that came from
stage 1.

## 3. RP-207 closeout shells

**L-1 (major) The allowed pooled figures contradict each other.** FR-004, SC-004 and the file header say the one O + P2
row is the only pooled figure allowed. The copied b134 sections also allow: the pooled T1 + RR-1 estimate (seeds 2, 3,
31, 32), one RR + P3 sensitivity row, T1b segments pooled as one line, and L2's three segments as one line; the P1 list
allows summed inventory figures. A filler can read either rule.
Fix: one exhaustive list of allowed pooled figures in the header, each with its rows, statistic and source; SC-004 counts
"0 pooled figures outside that list"; segment-to-line pooling is listed as "one line, not a pooled figure".

**L-2 (major) The O + P2 row has no defined content and no build check.** The shells do not say which fields the pooled
row holds or which statistic. Neither the O nor the P2 field table has a build or binary sha256 row, so the rule "lanes
on different builds or keys are never pooled" cannot be checked for the one pooled row that is allowed.
Fix: define the row now as counts only: rows sent, rc 0 rows, rc 3 rows by class, billed and booked USD, written
"k of n", per arm (O, O-min), no rate and no test; add "build label and binary sha256; key" to both lanes' facts as a
dated note; compute the row only when both binary sha256 values and the key are equal, otherwise write "not computed
(different build or key)".

**L-3 (major) Some allowed sentences need numbers that no slot or source holds.** The RR-1 estimate and the verdict "T1
replicated / not replicated", the T1b verdict sentences, RR-2..RR-5 arm samples as sensitivity rows, O vs O-min "as
protocol O's analysis defines" and O's rc 3 rate have no row in the §1a or O tables, and the fill rule allows only the
lead's process facts. Who computes them, from which file and with which statistic is not fixed.
Fix: the closeouts carry none of these; each section names the one analysis file (path and sha, fixed before T6) where
that result will appear, and the closeout points to it. If any must stay, add a slot with its source file, field,
statistic and rounding before T6.

**L-4 (major) Denominators are not defined.** "Mean per cell" (over cells sent, reached, or rc 0; with or without
zero-billed refused attempts), "the rc 3 rate as a property of O's arm settings", and "mean per row" for O and P2 have no
denominator, so it can be chosen after the totals are known.
Fix: mean billed USD per cell = billed total / cells that reached the model; max = largest billed amount of one cell
(all its attempts); an rc 3 figure is written "k of n rows sent, per arm", never pooled across arms.

**L-5 (major) Cell or attempt is not fixed as the counting unit.** "Cells planned / sent / reached", "rows sent" and the
rc counts do not say whether a cell rerun as attempt 2 on another key counts once or twice.
Fix: all counts are cells; attempts get their own row ("attempts; attempt-2 reruns; key of each"); a rerun cell is
counted once, in its final class; billed spend includes every attempt.

**L-6 (major) No balance check.** Nothing forces planned = sum of the X-2 classes, so a missing class can go unnoticed.
Fix: each filled instance ends with a balance line "planned n = class 1 + ... + class 7"; any gap is written
"unreconciled, under review", never zero.

**L-7 (minor) A line that straddles the key-3 release.** Frozen ring lines may run on key 3 and then key 5 after its
logged release. The shells do not say how such a line is reported.
Fix: report it as one line with the key of each cell in the attempts row; no figure is pooled across lines on different
keys or builds.

**L-8 (minor) Missing section 3.** The shells go from §2 (O) to §4 (P5); §3 is P1 in b134.
Fix: add a one-line §3 "P1 is not a closeout; see `p1-scale-reference-fields.md` (fixed at 9aeddb55b)".

## 4. P1 scale-reference field list

**P-1 (major) Field 10 joins two kinds of not-run.** "Not run (funds) count; binary cap refusal" puts a key-4 spend
refusal and a dry-run cap or key-room refusal under the 2.00 USD floor (deviation items 61-62, by commit subject) in one
row. Neither is defined as "not run" rather than failure.
Fix: three counts: not run (funds), not run (cap), not run (time) (X-2 classes 3-5); each is "not run", never an rc 3,
never a failure and never in the denominator of fields 8 and 9.

**P-2 (major) Fields 8 and 9 have no set.** "USD per row: mean and max per cell" and "wall time per song: median and
range" do not say over which rows (sent, reached, rc 0 songs), or whether rc 3 rows' times are included.
Fix: field 8 over rows that reached the model; field 9 over rc 0 songs only, with rc 3 rows' times listed apart; not-run
rows excluded from both.

**P-3 (minor) Per-segment rates are neither allowed nor excluded.** "Never one rate across them" suggests a rate per
segment is allowed; "Excluded: any pooled P1 failure rate" does not settle it.
Fix: counts only, written "k of n rows sent" per segment; no percentage.

**P-4 (minor) The build label has no identity for the patch.** "optimised build 65bcd68d7 + p1-stream patch" names no
sha for the patch.
Fix: the label carries the binary sha256 prefix of field 1 for the segment cited.

## 5. T1 and T2 reports and analysis plan (with deviation 001)

**T-1 (major) The report header does not pin deviation 001.** The header pins the plan only; deviation 001
(848405f37, blob a0b3514750753e49) governs where it differs, and RT-3 checks against both.
Fix: add deviation 001's commit and blob sha256 (and any later deviation) to the header before any released file is
opened.

**T-2 (major) A rule can still be withdrawn after T1 values are known.** 210-1 lets the research lead "withdraw" a
rule (it then reads "not applied") with no exposure statement and no deadline, while T1 has already run. Withdrawing a
rule is as outcome-sensitive as changing it.
Fix: every confirm or withdraw is committed before T6 with an exposure statement; a withdrawal by an author who has seen
any T1 or T2 value, or who does not say, is reported beside the rule, and the rule still decides the verdict.

**T-3 (major) Rule (c) and T1.5 do not fix which cells' cost counts.** "Tools USD per accepted cell" may use all cells
run or only complete pairs.
Fix: rule (c) uses the complete pairs of T1.2 only (billed USD of those cells / their accepted count, per arm); T1.5
shows all-cell figures beside it, labelled.

**T-4 (major) Never-started and stopped cells are not placed in the T1 sensitivity.** T1-R11's sensitivity counts only
provider-refused cells as not accepted; cells not run (funds, cap, time) or stopped mid-cell are "missing" in §5 but the
sensitivity rule does not say whether they enter it.
Fix: X-2 classes 3-6 are excluded from both the primary and the sensitivity, listed by class, never imputed; only class
7 enters the sensitivity.

**T-5 (major) T2.3's statistics are not all fixed.** "mean f" per cell does not say which blocks (210-4 fixes it only for
the decision rule); loop_limit hits, approvals, USD and wall time "per song" do not say mean or median; "completed
songs" is not defined.
Fix: mean f per cell over the tokens_effect block set (all four f defined); every other "per song" column = mean over the
rows of complete blocks; wall time also as median and range; completed song = rc 0 with a written .mid, per the
accepted field map.

**T-6 (minor) Rule (a)'s denominator.** "Tools cells run" may or may not include cells outside complete pairs.
Fix: tools cells that reached the model, all of them, stated in T1.4.

**T-7 (minor) A mid-cell stop under 210-8.** With "the first attempt with model output is the record", a cell stopped
mid-cell on attempt 1 and finished on attempt 2 stays missing and attempt 2 is listed only. This is consistent, but not
said, so a filler could reach for attempt 2 after seeing it.
Fix: one sentence in deviation 002: "a class 6 first attempt stays the record; a later complete attempt is listed and
never used".

**T-8 (minor) Key events have no slot in T1.** T1.1 and T1.5 list files and operational events but no key per cell.
Fix: add the key of each attempt to the operational-events line (T1.5 and T2.6).

## 6. What is already sound

- RP-031: every registered statistic has a named command (steps 11-13), Holm on ITT only, test direction, engine seeds,
  arm C cell source, variance-block statistic and the undefined-key sensitivity are fixed by pre-analysis rulings; the
  fill record pins the skeleton, the registered texts and the method-8 bytes, and the 288-cell recount reproduces.
- RP-207: the shells copy b134 unchanged, placeholder counts reproduce (48 / 25 / 10 / 9 / 16), billed and booked are
  side by side, "unknown (lead: reason)" replaces any missing value, and P1 is kept out of the closeouts.
- RP-210: the T1 interval (method 10, z = 1.644854, method 8 as a named sensitivity), the T2 bootstrap (seed, 10,000
  resamples, nearest rank, favourable-exclusion rule) and the verdict sentences are fixed in code with sha256 values and
  planted checks, including the null table of 210-6.

## 7. Counts

| Area | Major | Minor | Total |
|---|---|---|---|
| All shells (X) | 4 | 1 | 5 |
| RP-031 (R) | 5 | 5 | 10 |
| RP-207 closeouts (L) | 6 | 2 | 8 |
| P1 field list (P) | 2 | 2 | 4 |
| T1/T2 (T) | 5 | 3 | 8 |
| **Total** | **22** | **13** | **35** |

0 blockers. Every fix is a dated pre-T6 note; none needs a registered or frozen text to change.
