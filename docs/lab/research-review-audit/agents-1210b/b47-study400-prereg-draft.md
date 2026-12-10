# B47: preregistration draft, the 400 USD tools study (protocol 400-T v2)

Date: 2026-12-10 (EST). Author: research agent B47 for the research lead. Doc-only draft. It registers, seals, draws
and spends nothing. Nothing was built or run. No existing file is edited. No RC1 outcome, adherence value or study
output was read or is stated. Every number below is a planning value, a code constant or a published golden row.

**Status: DRAFT, not frozen.** It freezes when the owner answers decisions 1-3 of b42 (and 6-11, which b42 lists as
"needed before the study protocol is drafted"), the open markers are resolved, and the freeze checklist (section 12)
is fully ticked. Every place that waits on the owner carries a visible marker **[pending owner decision N]**, with the
recommended option written in the text and the alternatives in a footnote. N is the b42 item number.

Sources: b19 (design v2, governing), b14 (brief-set custody, seal, salt and seeds), b15 (red team F1-F25), b2 (design
v1, only where v2 keeps it), b40 (crosswalk lessons L01-L53), b16 (research ledger and Spec Kit), b42 (decisions),
b9 (fullsong route changes C1-C10, FS-A..C), b3 (literature lessons 1-5), `rulings-2026-12-10.md` sections 34-49.

---

## 1. Study information

### 1.1 Title

"Do read-only song tools and an on-demand draft check change how often one model writes valid windows of short
four-track MIDI songs? An exploratory paired three-arm comparison of Claude [model id pinned at freeze] at low effort
on one route." [pending owner decision 1] [pending owner decision 6] [^d1] [^d6]

The four limits (one model, one route, one four-track template, low effort) are in the title on purpose (b15 F21).

### 1.2 Label

**Exploratory.** The study gives estimates with 95% intervals. It makes no "proved" claim, uses no p value and no
alpha, and the abstract has no verdict words. [pending owner decision 2] [^d2]

Registration: this protocol, once frozen, is committed on research/paper with its sha256 and a dated EST time, and
quoted by amendment B (expected 006). That private timestamped commit is the preregistration. The independent research
and statistics reviewer is named later by the owner; the name is recorded in the deviation log before the main block
opens. [pending owner decision 2] [pending owner decision 10] [^d2] [^d10]

### 1.3 Research question

Inside one attempt at writing an eight-bar window, does giving the model read access to the song plus an on-demand
draft check change the share of windows it gets accepted on the first attempt, compared with giving it the same
validator feedback as plain turns at the same turn cap?

### 1.4 Hypotheses (exploratory; estimation targets, not tests)

- **E1 (primary estimand).** The mean, over briefs, of the paired difference d = Y_T - Y_P+ in first-attempt window
  acceptance share (Y, section 4.2). No direction is stated in advance.
- **E2 (key secondary S1).** The mean paired differences Y_P+ - Y_P (in-attempt validator feedback) and Y_T - Y_P (the
  shipped tool variant against no tools; labelled "includes validator access").
- **E3 (key secondary S2).** The paired difference in the share of whole songs that are acceptable (section 4.3),
  T vs P+.

Smallest effect of interest: **delta = 1/16 = 0.0625** (one window per song). It is used only to size n and to name
the result category in the results text (section 5.6). [^conf]

### 1.5 What the study does not claim

The outcome is validity plus tool-blind guards, not musical quality. Under the project's no-participant rule, no
listener outcome is evidence of quality (b15 F25). The tools are harness tools with the meaning of the registry's score
readers; the study does not test the MCP transport (b15 F5, b19 2.7). Results cover one model, one route, one template,
one tool set and low effort. A same-design local Qwen run, if made, is a separate exploratory table and is never pooled
(b3 lesson 5).

---

## 2. Design plan

### 2.1 Study type

Paired within-brief experiment. Each brief, with one seed, runs once in each arm (a "triple"). Three arms. No human
participants. [pending owner decision 1] [^d1]

### 2.2 Arms (b19 2.1)

| Arm | Name | What it gets inside one attempt | Calls per attempt |
|---|---|---|---|
| P | plan_only | One request; no tools; no in-attempt feedback | 1 |
| P+ | plan_feedback | No tools. After each draft the harness runs the same acceptance check `window_check_draft` runs and, if rejected, returns its issue lines (code, path, message, at most 20, the same text the tool returns) as a plain user turn. If the first draft is accepted it is final. The last turn asks for the final answer. | at most N = 3 |
| T | tool_use | The six read-only tools of 2.4; the MG-1101 final turn without tools is pinned on and counted inside N | at most N = 3 |

All arms: repairs 2 after a failed attempt; each repair turn carries the validator's issue codes (codes only, as the
route does today).

Primary contrast: **T vs P+**. Both have the validator and the same turn cap, so the difference is read access to the
song plus deciding when to check. Key secondary contrasts: P+ vs P and T vs P.

Fallback (only by the pilot rule of 6.3): two arms, **P+ and T**, never P and T.

### 2.3 Matched settings (one frozen command list)

Same in all arms, written once in the command list (R24) and hashed:

| Setting | Value |
|---|---|
| Model | newest Opus, pinned by exact id at freeze [pending owner decision 6] [^d6] |
| Effort | `--effort low` [pending owner decision 6] [^d6] |
| Temperature | provider default (the route sets none); stated |
| `--max-tokens` | 3000 |
| `--repairs` | 2 |
| `--critique` | 0 |
| `--workers` | 1 |
| `--context` | `none` [pending owner decision 7] [^d7] |
| `--rich-tools` | no; `metrics_catalog` not offered |
| `--check-draft` | yes, with the shared text below |
| Tool turns | N = 3 calls per attempt in P+ and T (`--tool-turns`; 2 if MG-1101 adds a call beyond the loop limit, so the total stays 3) |
| MG-1101 final turn | on |
| Per-song cap | C, one value for every song in every arm (6.2) |
| Form | rung F16 (2.5) |
| Brief and seed | same per triple |

Fixed strings (constants, quoted in `result.json` as `instruction_shared`, `instruction_tools_only` and the P+
feedback template):

- Shared, all arms: "Before answering, make sure the window follows every rule above."
- T only (the only text difference besides the `tools` list): "You may use the listed tools to read the song and to
  check a draft."
- P+ feedback turn: "The draft was checked and has these issues: <issue lines>. Fix them and answer again."

Matched-request rule (C7 extended to P+): after removing the `tools` list, the T-only sentence and the P+ feedback
turns, the first request of every attempt is byte-equal across all three arms, window by window. A planted
one-character change must fail the test.

### 2.4 Tool set (arm T)

`score_summary`, `score_sections`, `score_notes`, `score_harmony`, `score_motifs`, and `window_check_draft` with its
metric part off by a strict flag (FS-D). The study calls them "read-only song tools".

### 2.5 Form (rung F16)

4 tracks (drums, bass, harmony and lead roles from the brief's preset), 4/4, 32 bars in 2-3 sections of 8 or 16 bars,
giving **16 eight-bar windows**, all written by the model (no native fill). About one minute at 128 BPM. The form,
turns, flags, guards and delta are frozen before the pilot and never change after it (b15 F23).

### 2.6 Study build

One qualified release, named by commit and binary sha256 at freeze, copied out of any build tree (never a gate or
slot binary). Every row in 10.1 is recorded pass on that release. The study never runs on the RC1 frozen bin-root or
the reserve build.

### 2.7 Blinding

- No person reads a song during the study. The acceptance oracle computes every outcome.
- The analyst (research lead session) sees no brief text, no per-brief attribute, no per-brief seed and no per-arm
  value until the main block ends (section 7).
- Arm labels in the result files are needed by the driver and cannot be hidden from the operator. The operator log
  prints process fields only (L47, 10.2).

---

## 3. Sampling plan

### 3.1 Unit and pairing

- Unit: one brief. Each brief has one seed and runs once per arm.
- Pairing: by brief. For each brief i the analysis uses Y_T,i, Y_P+,i and Y_P,i.
- Window outcomes are not independent units; they enter only through the per-song share.

### 3.2 Briefs: a generated grid, no authored text (b19 2.6, b15 F4, F20)

Briefs are drawn from a published grid by a recorded RNG. No research author writes any free text. A brief is a
record of structured values only; the route builds every request phrase from them (FS-B+).

| Axis | Levels | Weight |
|---|---|---|
| Preset | every preset the route accepts on the qualified release, listed at kit freeze | equal |
| Tonic | 12 pitch classes | equal |
| Mode | major, minor | equal |
| Tempo band | three bands fixed at kit freeze (proposed 70-99, 100-129, 130-160 BPM, each clipped to the preset's declared range); integer tempo drawn uniformly inside | equal |
| Section pattern | four fixed 32-bar patterns of 2-3 sections (proposed 16+16, 8+16+8, 16+8+8, 8+8+16), labels from the release's form parser list | equal |
| Fixed | 4 tracks, 4/4 | stated |

The proposed tempo bands and patterns are research rulings, reversible until kit freeze.

Record format: b14's `mg.study400t.brief/1` reduced to the fields above (`schema`, `brief_id`, `title` = `brief_id`,
`preset`, `key`, `tempo`, `metre` = "4/4", `form`, `roles`, `attributes`, `kit_sha256`). `prompt_text`,
`author_code`, `originality` and `reductions` are dropped (no authored text, one rung). The seed is not in the record.

Parts of b14 that **apply**: roles and what each may see (b14 section 1), custodian, salt commit-reveal, seed
derivation and exclusion list, canonical JSON, tranche and root manifests, the attribute-duplicate rule A1 against
earlier sets, the in-pool signature rule (b14 4.4, with "ordered section labels" read as the pattern id), the holdout
gap statement (b14 4.6), acceptance checks A1, A2, A4 (rung F16 only), A5 (attribute rules only), A6, A7, A9-A12.
Parts that **do not apply**: authoring, prose lint, banned words, text measures T1-T5 (no authored text exists),
rung reductions, A3 and A8.

Disposition of an A1 or signature hit: the custodian redraws that slot from the next RNG value (k = 1, 2, ...) and
logs the redraw count. No value is chosen by hand.

### 3.3 Custody, pool size and sealing [pending owner decision 3] [^d3]

- **Custodian:** a fresh agent session started by the PM for this job only, with the owner as fallback. Not the
  research lead, not engineering.
- **Salt holder:** the PM, who never sees a brief.
- **Pool:** seal about 215 grid briefs. The pilot draws **6** from a separate RNG stream that never enters the
  analysis. The main set is the first **78** (1.3 x the n ceiling of 60) of the sealed pool in salt order; the study
  uses the first n of them. Unused briefs stay sealed for a later study and need a fresh overlap audit before any use.
- **Overlap:** attribute rule A1 against RC1, protocol O, M3, T1/T1b/T2/RR, A5 and the tuning prompts (sources
  S1-S8 of b14 4.1, holdout excluded) and the signature rule inside the pool both report 0, run by the qualified
  MG-1110 tool, twice, with byte-identical reports.
- **Seal order:** kit freeze commit (hash only: this protocol, grid, preset list, source register, exclusion list,
  tool version) -> draw -> audit -> tranche archives -> salt commit (PM, sha256 only) -> root seal commit -> salt reveal
  -> seeds, order file and pilot/main split computed and hashed.
- **Opening:** the pilot set opens to the operator after the split is recorded and every 10.1 row is pass. The main
  set opens only after the pilot triggers are recorded and n is fixed (6.3).

### 3.4 Seeds and order

- One seed per brief by b14 section 6: seed = 1,048,576 + (first 8 bytes of sha256("mg.study400t.seed/1" || salt ||
  brief_sha256 || k)) mod (2^31 - 1,048,576), smallest k that is in no exclusion list and unused. Seeds 4 and 5 and
  every RC1 or O seed are on the exclusion list.
- Triple order: sort by sha256("mg.study400t.order/1" || salt || brief_sha256).
- Arm order inside a triple: position i (1-based) in the order file takes permutation ((i - 1) mod 6) of the six
  orders, listed in this fixed sequence: (P, P+, T), (P+, T, P), (T, P, P+), (P, T, P+), (T, P+, P), (P+, P, T). The
  rotation is exactly balanced when n is a multiple of 6 and within one triple of balance otherwise. Fixed in the NE6'
  order file before any send.

### 3.5 Sample size

Half-width of the primary 95% interval, h = t(0.975, n - 1) x SD_d / sqrt(n). SD_d is a planning value until the
pilot.

| SD_d | n = 40 | n = 50 | n = 60 |
|---|---|---|---|
| 0.10 | 0.032 | 0.028 | 0.026 |
| 0.15 | 0.048 | 0.043 | 0.039 |
| 0.20 | 0.064 | 0.057 | 0.052 |
| 0.25 | 0.080 | 0.071 | 0.065 |

n = 60 reaches h <= delta for SD_d up to about 0.24. **n is capped at 60.** n is fixed by the pilot rule (6.3) and
never changed after the main set opens.

Method minimums (L29): the paired t interval is used at n >= 30; the bootstrap at n >= 30; Newcombe method 10 has no
minimum n but needs the margin rules of 5.3. If the funded n is below 30, the study is released, not run (6.3 makes
this impossible: the smallest fundable n is 35).

### 3.6 Budget arithmetic (400 USD) [pending owner decision 11] [^d11]

Planning prices: 4 and 20 USD per million input and output tokens (code constants; checked against the published
price of the pinned model at freeze, and the table recomputed if they differ). Mid assumptions (b19 2.9): first input
5000 tokens (T adds 1200 for tool definitions); 1200 output tokens per answer; each extra call adds the prior output
plus about 300 returned tokens; calls per attempt P 1, P+ 1.5, T 2.5; attempts per window P 1.3, P+ 1.2, T 1.15.
Mid per song: P 0.92, P+ 1.32, T 2.25 USD; triple 4.49 USD. Low = 0.6 x mid, high = 2 x mid.

Split: 400 = 40 reserve (in-flight reservations and overruns; never used to add briefs) + pilot (cap 50) + main room,
with a 10% allowance in the main room for provider-side reruns.

| Price | Pilot USD (24 songs) | Main room USD | USD per triple incl. 10% (P+ and T pair) | n fit, 3 arms | n fit, 2 arms | Plan at that price | Planned spend excl. reserve |
|---|---|---|---|---|---|---|---|
| low | 22.6 | 337.4 | 2.96 (2.36) | 114 | 143 | 3 arms, n 60 | 200 |
| mid | 37.6 | 322.4 | 4.94 (3.93) | 65 | 82 | 3 arms, n 60 | 334 |
| high | 50.0 (cap binds) | 310.0 | 9.88 (7.85) | 31 | 39 | 2 arms, n 35 | 325 |

Check of the mid row: pilot = 6 x 4.49 + 3 x (1.32 + 2.25) = 26.94 + 10.71 = 37.65; main room = 400 - 40 - 37.6 =
322.4; 322.4 / 4.94 = 65.3. High row: n fit 2 arms = 39, rounded down to a multiple of 5 = 35 (6.3), spend 35 x 7.85 +
50 = 324.8. b19's "n 39: 356" did not apply the multiple-of-5 rounding; this draft rounds n down to fit (6.3).

The 0 USD local Qwen pre-pilot (6.1) replaces the call and token assumptions with counts before any paid send. Only
the pinned model's prices are applied to those counts; Qwen outcomes are never shown or used.

### 3.7 Stopping rules

- **No stopping on results.** There is no interim analysis. Nobody computes Y, S2 or any guard value before the main
  block ends.
- **Per song:** the cap C stops a song; every window not yet accepted counts as not accepted (a design stop, not
  missing data).
- **Per triple:** the driver starts a triple only if the remaining main room covers 3 x C (2 x C in the two-arm
  fallback). If not, the main block ends; the remaining triples are "not run (budget)".
- **Keys:** a spend refusal switches to the next key and reruns the refused song as the same cell (5.7). The main
  block ends only when every key refuses; triples not complete then are "not run (keys)".
- **Pilot:** stops when its 50 USD cap binds (6.2).
- **Driver fault:** the driver stops at the first unexpected exit; the run resumes only after a dated deviation entry
  (section 8). The driver is never replaced silently (L22).

---

## 4. Variables

### 4.1 Manipulated

Arm (P, P+, T), as in 2.2. Everything in 2.3 is held equal.

### 4.2 Primary outcome: first-attempt window acceptance share (Y)

For one song (one brief in one arm):

- **Window:** one of the 16 planned eight-bar window tasks of the F16 form, indexed 1-16 in plan order.
- **First attempt of a window:** the first sequence of at most N provider calls for that window (1 call in P), before
  any repair turn.
- **Accepted on the first attempt:** the first attempt ended in an answer that the acceptance check
  (`ingestRoleResultJson` on the qualified release) accepted and the route committed to the song.
- **Y = A1 / 16**, where A1 = the number of windows accepted on the first attempt. Windows never reached (halt, cap
  stop) count as not accepted. Denominator is always 16.
- **Source:** computed by the NE5' acceptance oracle from the per-window outcome records of `result.json` (FS-C, b9
  C8: per-window outcome and first-attempt acceptance count) cross-checked against the wire log. The oracle value is
  primary; the route's own count is a check field only. [pending owner decision 6] [^d6]
- **Field map:** the exact `result.json` field names and the wire-log line types are copied into Annex F of the frozen
  protocol from FS-C's golden key list before the pilot (L33). A field missing on the study build blocks the pilot
  (L40).

### 4.3 Key secondary S2: whole song acceptable (binary per song)

A song is acceptable when all hold: (1) the run ended normally, with no unresolved `uncertain` request and no cap
stop; (2) every one of the 16 windows was accepted after repairs; (3) the structure check passes (4 tracks, 32 bars,
the pattern's sections, 0 notes outside their window); (4) the exported `.mid` is valid and matches the recorded
sha256; (5) every surviving guard is inside its band (4.5). Computed by the NE5' oracle.

### 4.4 Descriptive variables (no intervals)

Final acceptance share after repairs; repair turns; provider calls; check calls (P+ feedback turns, T
`window_check_draft` calls); tool calls by tool; songs in T with no tool call (counted in T, b3 lesson 1); output
tokens per window; cache read and write tokens; billed USD per song from the wire log with booked-not-billed beside it
(rulings §34 G5); cost with and without cache credit; cost per accepted window per arm; first-attempt failures by
window order and section; each guard value; provider-side stop counts per arm; author-free brief strata counts (preset
family, mode, tempo band, pattern).

### 4.5 Guards (S2 only; never a quality score)

- Source: the newest metric guard list sealed before b19, named in Annex G by path and sha256 (NR2'). Each guard keeps
  its sealed band. No hand choice.
- Removed by rule: any quantity an offered tool, a P+ feedback turn or a repair turn returns (at least note count and
  pitch range per track, key, tempo, meter, sections, chords and harmony labels, motif definitions, every validator
  check).
- Zero-overlap check, both must report 0 on the exact study build: (a) static map, tool by tool, of every returned
  field to the catalog metric ids equal to or derived from it, written by one person and checked by a second who did
  not choose guards; (b) dynamic check on 5 mock fixture songs (0 USD): call every offered tool and the P+ feedback
  path over the full argument range, collect every returned key and number, and flag a guard whose id or name appears
  in a returned key or whose value equals a returned number to 1e-9.
- If fewer than 3 guards survive, a picker who has not read the tool list chooses from the catalog by a written rule
  (Annex G). The surviving list, both check outputs and the tool-text hashes are committed before the pilot.

---

## 5. Analysis plan

All analysis runs in the NE5' oracle and the analysis tool at commits named in the frozen protocol, with sha256 of
each binary or script. The analysis code is frozen by hash before the main set opens.

### 5.1 Primary

- Estimate: mean of d_i = Y_T,i - Y_P+,i over the n analysed briefs.
- Interval: **paired Student t 95%**, n - 1 degrees of freedom, t quantile computed (not tabled).
- Ties and zero differences are kept; no zero rule is needed (b15 F19).

### 5.2 Sensitivities of the primary

1. **Bootstrap:** brief-level percentile bootstrap of the mean of d. B = 10,000 resamples. **Seed 4000101.**
   Resampling draws n brief indices with replacement per resample; percentiles by the nearest-rank rule at 2.5% and
   97.5% (as rulings §34 T2-6). The generator is the analysis tool's documented PRNG, named with its version in the
   protocol, with a parity test against a recorded index sequence for the seed. An interval of [0, 0] is reported as
   is and does not exclude 0.
2. **Attempt-1 ITT:** Y computed from the first attempt of each song even when a provider-side rerun (5.7) exists.
3. **Complete triples:** if any triple is incomplete for a non-outcome reason, the primary is shown on complete
   P+/T pairs (the primary set) and on complete triples.

### 5.3 Key secondaries

- **S1:** P+ vs P and T vs P on Y, same method as 5.1 and 5.2 item 1 (bootstrap seeds **4000102** and **4000103**),
  labelled "decomposition".
- **S2:** whole-song acceptable, T vs P+, paired binary. Table of pairs (e, f, g, h) = (both acceptable, T only,
  P+ only, neither) is reported in full. Interval: **Newcombe (1998) method 10 at 95%** (Statistics in Medicine
  17:2635-2650, p. 2639), as ruled in §36: Wilson score limits for each marginal proportion without continuity
  correction, combined through phi whose numerator is max(eh - fg - n/2, 0) when eh > fg and eh - fg otherwise
  (negative phi used as computed); phi = 0 only when (e+f)(g+h)(e+g)(f+h) = 0; z = 1.959964.
  - Golden, required to pass before any S2 interval: (20, 12, 2, 16) gives 0.056156 to 0.329207; plus the §36 rows
    (35, 14, 0, 1), (1, 98, 0, 1), (27, 0, 0, 27), margin-zero (54, 0, 0, 0) and (0, 30, 0, 0), negative phi
    (2, 97, 1, 0), and a planted level test at 0.90 (z = 1.644854).
  - **Method 8** (plain phi; 0.061805 to 0.324162 on the first golden row) is shown beside it as a sensitivity row,
    labelled method 8.
  - The repo function labelled method 10 computes method 8 and is not used for S2 (MG-1129 / ST-M10 must land first;
    it blocks the analysis, not the pilot).
- S2 for P+ vs P and T vs P is descriptive only: counts (e, f, g, h), no interval.

### 5.4 Multiplicity

- One primary. Three key-secondary intervals (S1 two, S2 one). Four 95% intervals in all, reported unadjusted and
  labelled so; the paper says family-wise coverage is not controlled.
- No other variable gets an interval. Descriptive tables carry counts, means and ranges only (b15 F18).
- The abstract cites only the primary, S1 and S2, as estimates with intervals.

### 5.5 Abstract and results wording

- Abstract: "the difference was X (95% CI a to b)". No verdict words.
- Results text only, one category per interval, by this rule:
  - "above delta": lower limit > 0.0625;
  - "below delta": upper limit < -0.0625;
  - "within plus or minus delta": the whole interval lies inside (-0.0625, 0.0625) (stricter than a 5% TOST; stated);
  - "unresolved": otherwise.
- No "lower" wording for an arm when provider-side stops explain the difference (5.7).

### 5.6 Exclusions

- **Briefs:** a brief is excluded only for a hard overlap flag found after the root seal (b14 4.7). It is logged and
  not replaced. No brief is excluded for its outcome.
- **Songs:** no song is excluded for its outcome. A cap stop, a model-side halt, a loop-limit stop or a refusal in
  content is an outcome.
- **Pilot songs** never enter the analysis.
- **Operational missingness:** a triple member missing for budget, keys or a driver fault that is not resolved by a
  same-cell rerun is "not run" with its reason. The primary uses every brief with both P+ and T present; S1 uses the
  pairs present for that contrast. Every intended triple is listed with its status.

### 5.7 Provider-side stops and the rerun-once rule [pending owner decision 9] [^d9]

- A frozen classifier (part of NE5', tested on planted logs before the pilot) reads each wire log. **Provider-side:**
  transport error, timeout, HTTP overload or server error, `uncertain` request, spend or credit refusal.
  **Model-side:** invalid answer, loop limit, refusal in content.
- A song halted provider-side is **rerun once as the same cell** (row, brief, seed, settings, order) as attempt 2 in
  its own `-a2` folder, keeping the attempt-1 log. A spend refusal also switches to the next key (CLAUDE.md "Paid key
  switching"). No request is ever resent inside a run, and an uncertain request is never resent.
- The song's outcome is its last attempt that reached the model (rulings §34 G2; "reached" = input + output tokens
  > 0, §45 item 1). If attempt 2 also halts provider-side, the song is scored as reached: windows not accepted by the
  stop count as not accepted, and the song is flagged.

### 5.8 Optional listening [pending owner decision 8] [^d8]

One owner-only blind session, at most 60 minutes, seeded draw, answer key outside the listening folder, packet
defaults of rulings §34 and §44 (seeds fixed in the listening protocol before any song exists). Part A is labelled
"conditional on both songs passing" with strata counts. Counts only, own table, never pooled, never in the abstract,
never evidence of quality.

---

## 6. Pre-pilot, pilot and funding triggers

### 6.1 Pre-pilot (0 USD)

Local Qwen, 6 development briefs (not from the sealed pool), all three arms on F16, on the qualified release. The
script prints only calls, tool calls and tokens per arm, priced at the pinned model's rates. It prints no acceptance
value. The cost table of 3.6 is recomputed from these counts and committed before any paid send.

### 6.2 Paid pilot (cap 50 USD)

6 pilot briefs x 3 arms, plus a same-brief, same-seed retest of P+ and T on the first 3 pilot briefs (24 songs).
Run in the pilot order file under the same rotation. If the 50 USD cap binds, the pilot stops; triggers use completed
songs; fewer than 3 complete triples makes T1'' and T3'' unknown.

Per-song cap rule: **C = 1.5 x the largest billed USD of any arm-T pilot song**, the same C for every song in every
arm of the main block. It is a safety stop, not a treatment. Spend is unequal by design and reported (b15 F10). For
the pilot itself, the per-song cap is the arm-T worst case W from the FS-A dry run.

### 6.3 Triggers (the script shows no per-arm mean and no sign)

- **T1'' cost:** c = 1.5 x the largest billed song per arm; n_fit3 and n_fit2 by the 3.6 arithmetic from these c.
  Met for three arms if n_fit3 >= 40; else met for two arms (P+, T) if n_fit2 >= 35; else not met.
- **T2'' technical:** at most 2 provider-side halts per arm after reruns; no unresolved `uncertain` request.
- **T3'' noise:** pooled SD of the pilot paired differences (T - P+ and P+ - P) and the retest SD of P+ and T;
  n_needed = smallest n with expected h <= 0.0625 at 1.25 x the larger SD. Met if n_needed <= min(60, n_fit).
- **T4'' informative:** at least 0.3 of the pilot T - P+ pairs have d not equal to 0 (shown as a count only).
- **T5'' readiness:** every row in 10.1 recorded pass on the qualified release; pool sealed; overlap 0; the L39 and
  L40 checks of 10.2 pass.
- **Decision:** all met -> fund **n = min(n_needed rounded up to a multiple of 5, n_fit rounded down to a multiple of
  5, 60)**, three arms if T1'' is met for three, else two. Unknown is not met. The owner accepts or releases. Only n
  and the two-arm fallback may change after the pilot.

---

## 7. Outcome-blind rules

1. This protocol, the analysis code (by hash), the oracle commit, the guard list and the field map are frozen before
   the first paid pilot send.
2. Pilot and trigger scripts print counts, SDs without sign, costs and process fields only. No per-arm mean, no
   direction.
3. The analyst sees no per-arm value, brief text, per-brief attribute or seed until the main block ends and its end
   record (spend, count of triples, status list) is committed.
4. The operator log and every driver message print process fields only (L47). Result fields (acceptance counts,
   guard values, S2 flags) go only to result files, which nobody reads before the end record.
5. Nobody computes any outcome during the main block, including for checks. Integrity checks read hashes, exit codes
   and file presence only.
6. After the end record, the analysis runs once, as frozen. Any further analysis is labelled post hoc.

---

## 8. Deviations procedure

- One place: the study's deviation log (one file, named at freeze; L52). Entries are appended in order, never
  pre-numbered, never edited; corrections are new entries.
- Each entry: date and EST time; what changed; why; whether any outcome had been read (it must say "none" for any
  change before the end record); who approved, with the owner's words quoted and timed for any material change.
- Material (owner approval required): arms, primary, form, flags, guard list, n after the main set opens, budget,
  analysis method. Minor (research lead): wording, file paths, a driver fix that changes no request.
- Drivers and scripts are pinned by sha256 (L22). A replacement before the main set opens needs a deviation entry
  and a new hash in the protocol's pin table. After the main set opens a replacement needs a material entry, and the
  songs already run keep their recorded driver hash.
- Sealed files (this protocol once frozen, amendments, seed file, order file, root manifest) are never edited.

---

## 9. Data and song keeping

- Every song is kept as `.mid` plus `.mgproj` in MidiGenesis-out under one study folder per block (pilot, main),
  `<arm>/<brief_id>/` with attempt suffix folders (`-a2`), never overwritten or deleted (L25, L46).
- Per run: `result.json`, `dry-run.json`, the wire log, the checkpoint, the settings line, the kept `.mid` sha256.
- One `index.csv` per block with brief id, arm, attempt, seed, path and sha256. The repository commits only paths and
  hashes.
- Bundles above 100 MB are split with a sha256 sidecar (L45).
- No key material or transcript in any kept file (MG-1080 scanner).
- Brief text and seeds are committed to research/paper only after the main block ends; until then the custodian
  holds the encrypted archive (b14 7).
- The evidence folder is backed up at each record step; nothing under it is deleted.

---

## 10. Readiness

### 10.1 Rows that block the paid pilot (b19 2.10)

Engineering: MG-1078 and MG-1079 (dry run, share cap, no resend); FS-A (b9 C1-C3, C9: W cells, real mock,
`--song-cap-usd`, strict options); FS-B (C4, C5, C7: brief input, F16 form, `--tool-turns`, matched prompts); FS-B+
(systemFor and tool-text changes: no fixed reference literals; brief values reach every request); FS-C (C6, C8:
settings line, kept `.mid`, result fields including cache tokens and per-window outcomes); FS-D (the `plan_feedback`
variant, `window_check_draft` metric part off, `metrics_catalog` not offered, P+ in the C7 hash test, MG-1101 inside
N); MG-1101; MG-1128 (plan limit and observability); NE5' (acceptance oracle for Y and S2, provider-side classifier,
goldens, planted failures); NE6' (order file with rotation, triple driver, rerun-once rule, own-PID checks, empty
spend read stops and never ends the block); C10/NE7 qualification on mock and local Qwen for all three arms.
Blocks the analysis only: MG-1129 / ST-M10 (true method 10 with the §36 goldens).

Research: NR1' (grid, draws, seal), NR2' (guard source and zero-overlap check), NR3' (F16 rung frozen), NR5'
(amendments A and B). [pending owner decision 10] [^d10]

Ids for FS-A..FS-D, NE5', NE6' are the lead's allocation; none is written here.

### 10.2 Study-readiness lessons (b40 flagged; each must be met before the pilot)

| Lesson | What went wrong in RC1-era lines | How this protocol meets it | Check at freeze |
|---|---|---|---|
| **L22** | Driver pins were replaced after protocols froze (T1b, T2) | Every driver and script is pinned by sha256 in the protocol's pin table; any change only by a dated deviation entry (section 8); no silent replacement (3.7) | Pin table filled; sha256 of each pinned file recomputed equal at the first pilot send |
| **L39** | A registered arm pair was equal by construction on the build (E31 B = C) | T5'' requires, on the exact study build: (a) the C7 hash test shows the arms differ only in the tools list, the T-only sentence and the P+ feedback turns; (b) a planted rejected draft makes P+ send at least one feedback turn and P send none; (c) T requests carry the 6 tool definitions and P and P+ requests carry 0; (d) a planted change of one character fails (a) | The four outputs committed with the build sha256 |
| **L40** | A primary's command was missing on the frozen build (E31 `album links`) | NE7 runs every arm end to end on mock and on local Qwen through the NE5' oracle on the exact study build; every field of Annex F and every S2 input is non-null in every run; the oracle exits 0 on each | Qualification log and field-presence report committed; a missing field blocks |
| **L47** | The operator log printed result fields next to process fields | The operator log, driver output and trigger scripts print process fields only (7.4); a planted test greps them for every result field name of Annex F and must find 0 | Grep test output committed |

Also used (L29): method minimums checked against n (3.5).

**Statement:** in this draft L22, L39, L40 and L47 are each met by a written rule and a named check. They count as met
for the pilot only when their checks are committed on the qualified release (freeze checklist items 9-12).

### 10.3 Trace of the b15 red team

| F | Sev. | Where this protocol handles it |
|---|---|---|
| F1 | blocker | P+ arm (2.2); primary T vs P+; tool-blind guards with two-way zero-overlap check (4.5) |
| F2 | blocker | Bundle split by P, P+, T (2.2); equal turn cap; P-ctx not affordable, stated as a limit with decision 7 |
| F3 | blocker | Primary is a per-song share out of 16 (4.2); whole-song binary is S2 |
| F4 | blocker | FS-B and FS-B+ (10.1); grid of brief values (3.2); "one four-track template" in the title |
| F5 | major | "Read-only song tools" (2.4, 1.5) |
| F6 | major | One shared text and one quoted T-only sentence; C7 hash test with P+ (2.3) |
| F7 | major | Guards from the earlier sealed list, filtered by rule; blind picker fallback (4.5) |
| F8 | major | N = 3 in P+ and T, repairs 2 in all; tokens and check calls per arm (2.3, 4.4) |
| F9 | major | Frozen classifier, rerun once, attempt-1 ITT sensitivity, no "lower" wording (5.7, 5.2, 5.5) |
| F10 | major | C from the pilot, same for all, unequal spend reported, cost per accepted window (6.2, 4.4) |
| F11 | major | One frozen command list including effort, critique 0, temperature (2.3) |
| F12 | minor | Cache tokens and cost with and without cache credit (4.4) |
| F13 | minor | Failures by window order and section (4.4) |
| F14 | major | delta = 0.0625; equivalence category; n sized for h <= delta (1.4, 3.5, 5.5) |
| F15 | major | Sign-free triggers on paired-difference SD, retest SD of P+ and T, non-zero share (6.3) |
| F16 | minor | Method 10 in full with goldens; method 8 beside it (5.3) |
| F17 | minor | Exploratory; intervals only; no verdict words in the abstract (1.2, 5.5) |
| F18 | minor | One primary, two key secondaries, rest descriptive (5.4) |
| F19 | minor | HL dropped; paired mean, ties kept (5.1) |
| F20 | major | Grid-drawn briefs, no authored text, custodian and salt (3.2, 3.3) |
| F21 | major | Four limits in the title; Qwen never pooled (1.1, 1.5) |
| F22 | major | 0 USD pre-pilot replaces assumptions; pilot cap 50 with a stated rule (6.1, 6.2) |
| F23 | minor | Only n and the fallback change after the pilot; pilot briefs from a separate stream (2.5, 3.3, 6.3) |
| F24 | major | Listening labelled "conditional on both songs passing", strata counts, never in the abstract (5.8) |
| F25 | minor | No-participant rule stated (1.5) |

Not adopted: b15 section 8 option B (a tool-blind brief-adherence score as key secondary). Reason: the grid's values
(key, tempo, metre, form) are written into every request by the route and enforced by the validator, so adherence to
them is tool-visible and near ceiling by construction; S2's tool-blind guards take that role. Stated as a limit.

---

## 11. Research ledger and Spec Kit

The study is tracked as a research feature (plan id R19-28 for this preregistration; ledger id unallocated) with the
eight Spec Kit skills and the nine research checklist items of b16 3.3. Its ledger form follows b42 decision 19, which
does not block the freeze.

---

## 12. Freeze checklist (all ticked before the protocol is frozen; items 9-14 before the first paid send)

- [ ] 1. Owner decisions 1, 2 and 3 answered and quoted with EST times; markers replaced by the answers.
- [ ] 2. Owner decisions 6, 7, 8, 9 answered and quoted; markers replaced.
- [ ] 3. Owner decisions 10 and 11 answered (amendment sealing; dated cap and keys).
- [ ] 4. Model id pinned; prices checked against the published price; table 3.6 recomputed if they differ.
- [ ] 5. Grid levels, tempo bands and section patterns frozen; preset list from the qualified release.
- [ ] 6. Annex F (field map) copied from FS-C's golden key list; Annex G (guard source, overlap outputs) committed.
- [ ] 7. Pin table: driver, oracle, analysis tool, order and trigger scripts with sha256.
- [ ] 8. Bootstrap PRNG named with version; parity sequence for seeds 4000101-4000103 recorded.
- [ ] 9. Every 10.1 row recorded pass on the qualified release (MG-1129 before the analysis only).
- [ ] 10. L39 checks (a)-(d) committed.
- [ ] 11. L40 qualification and field-presence report committed.
- [ ] 12. L47 grep test committed; L22 pin hashes recomputed equal.
- [ ] 13. Pool sealed; overlap 0; salt revealed; seeds, order file and split hashed.
- [ ] 14. Pre-pilot cost table committed; amendment B sealed with this protocol's sha256.

---

## 13. Pending markers in this draft

| Marker | Where | Recommended (in text) |
|---|---|---|
| [pending owner decision 1] | 1.1, 2.1 | Three arms P, P+, T; primary T vs P+; two-arm P+/T fallback |
| [pending owner decision 2] | 1.2 | Exploratory; private timestamped commit; reviewer named later |
| [pending owner decision 3] | 3.3 | PM-started fresh custodian session; PM holds the salt; seal about 215 |
| [pending owner decision 6] | 1.1, 2.3, 4.2 | Newest Opus by id, effort low, oracle values primary |
| [pending owner decision 7] | 2.3 | `--context none` in all arms |
| [pending owner decision 8] | 5.8 | Optional owner session, labelled; volunteers removed |
| [pending owner decision 9] | 5.7 | Rerun once as the same cell |
| [pending owner decision 10] | 1.2, 10.1 | Seal amendments A and B now, money later |
| [pending owner decision 11] | 3.6 | New dated 400 USD cap and new keys, split as in 3.6 |

---

[^d1]: Decision 1 alternatives. B: two arms only (P+, T) from the start, at a larger n (about 82 at the mid price; the
    interval narrows by about 14% versus 60, and the P+ vs P and T vs P contrasts are lost; S1 is dropped and the
    title becomes "an exploratory paired two-arm comparison"). C: return to the earlier H2/H3 scoped-editing question;
    this protocol would then not be used.
[^d2]: Decision 2 alternatives. B: exploratory, plus a public registration (for example OSF) of this exact text before
    the pilot; nothing else changes. C: confirmatory, registered publicly before the pilot with a named reviewer; see
    footnote [^conf].
[^conf]: Confirmatory alternative (decision 2C only). Hypothesis H1: mean d = Y_T - Y_P+ > 0. Test: one-sided paired t
    at alpha = 0.025 (equivalent to the lower 95% two-sided limit > 0). Power 0.80 at a true difference of 0.0625 and
    SD_d = 0.15 needs about n = (1.960 + 0.842)^2 x 0.15^2 / 0.0625^2 = 45.2, so 50 (multiple of 5); S1 and S2 then
    use Holm over three tests at family alpha 0.05, and the result categories of 5.5 are replaced by "supported / not
    supported". The guard picker must be blind to the tool list (already so), and the analysis code is frozen by hash
    (already so).
[^d3]: Decision 3 alternatives. B: the owner is the custodian; the PM holds the salt; pool about 215. C: as recommended,
    but seal only 84 briefs (78 main + 6 pilot) and draw a fresh pool for any later study.
[^d6]: Decision 6 alternatives. B: effort `medium` (closer to MG-375's run; about halves n, so the three-arm design
    likely falls to the two-arm fallback or to n near 30). C: product values primary instead of the oracle (the route
    would grade its own work; the oracle would become the check field).
[^d7]: Decision 7 alternative. B: `--context chords` in all arms; then T adds only note reading and on-demand checking,
    and the title drops "read access to the song" to "note reading".
[^d8]: Decision 8 alternatives. B: no listening in this study; 5.8 is removed. C: keep the volunteer plan O07, which
    needs a change to the no-participant rule and is outside this protocol.
[^d9]: Decision 9 alternative. B: no rerun; a provider-side halt counts as reached at the halt, and the provider-side
    count per arm is shown beside the primary with the 5.5 "no lower wording" rule.
[^d10]: Decision 10 alternative. B: seal amendments A and B only when the money is approved; the pilot still waits for
    both.
[^d11]: Decision 11 alternatives. B: a smaller first cap for the pilot only (50 USD plus the 40 reserve), the rest
    approved after the triggers. C: defer the study.
