# B47: preregistration draft, the 400 USD tools study (protocol 400-T v2)

Date: 2026-12-10 (EST). Author: research agent B47 for the research lead. Doc-only draft. It registers, seals, draws
and spends nothing. Nothing was built or run. No existing file is edited. No RC1 outcome, adherence value or study
output was read or is stated. Every number below is a planning value, a code constant or a published golden row.

Revision 2 (2026-12-10 EST): revised to answer the b54 red team (2 blockers, 10 majors, 13 minors). Each finding and
where it is handled is listed in section 14. Places that need engineering's route to behave a stated way carry the
marker **[engineering confirms]**; the pilot is blocked until engineering confirms each one (10.1).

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

Registration (recommended option, b54 M9): this protocol, once frozen, is committed on research/paper with its sha256
and a dated EST time, and quoted by amendment B (expected 006). Because the repository is private and its history is
controlled by the authors, the sha256 of the frozen protocol file is also posted publicly before the first paid pilot
send, on a timestamped public registry (OSF or an equivalent registry that records the posting time). The text itself
may stay embargoed until the paper; at release anyone can check the text against the posted hash. The posting URL and
time are recorded in the deviation log.

Independent statistics reviewer (recommended option, b54 M9): a reviewer who is not the research lead, not engineering
and not the custodian is named by the owner **before freeze**. The reviewer reads sections 3-7 and Annexes F and G
before freeze, and their written comments and the dispositions are committed with the frozen protocol. Freeze waits
for this (checklist item 15). [pending owner decision 2] [pending owner decision 10] [^d2] [^d10]

### 1.3 Research question

Inside one attempt at writing an eight-bar window, does giving the model read access to the song plus an on-demand
draft check change the share of windows it gets accepted on the first attempt, compared with giving it the same
validator feedback as plain turns at the same turn cap?

### 1.4 Hypotheses (exploratory; estimation targets, not tests)

- **E1 (primary estimand).** The mean, over briefs, of the paired difference d = Y_T - Y_P+ in first-attempt window
  acceptance share over the windows reached (Y, section 4.2). No direction is stated in advance. The contrast is
  labelled "read access, deciding when to check, and the turn structure of the tool loop" (2.2, b54 M5).
- **E2 (key secondary S1).** The mean paired differences Y_P+ - Y_P (in-attempt validator feedback) and Y_T - Y_P (the
  shipped tool variant against no tools; labelled "includes validator access").
- **E3 (key secondary S2).** The paired difference in the share of whole songs that are acceptable (section 4.3),
  T vs P+.

Smallest effect of interest: **delta = 1/16 = 0.0625** (one window per song). It is used only to size n and to name
the result category of the primary and S1 in the results text (section 5.5). It is not applied to S2, which is on a
different scale (b54 M2). [^conf]

### 1.5 What the study does not claim

The outcome is validity plus tool-blind guards, not musical quality. Under the project's no-participant rule, no
listener outcome is evidence of quality (b15 F25). The tools are harness tools with the meaning of the registry's score
readers; the study does not test the MCP transport (b15 F5, b19 2.7). Results cover one model, one route, one template,
one tool set and low effort. A same-design local Qwen run, if made, is a separate exploratory table and is never pooled
(b3 lesson 5).

The primary contrast T vs P+ is not a pure "read access" contrast. T and P+ have the same call cap and the same
maximum number of in-attempt checks (2.2), but in T a read call uses a turn that could have been a check, and T's
final answer is written in a turn after the last check, so it may differ from the checked draft. Both differences are
part of the contrast and are named in its label (b54 M5).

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

After a window fails its first attempt and both repairs, the route records that window as not accepted, leaves it
empty and **continues with the next window**; it does not halt the song (b54 B2). This is a requirement on
engineering's route, frozen in 2.3 and tested on a planted failing window in NE7 (10.2 L40). [engineering confirms]

Checks per attempt (b54 M5):

| Arm | In-attempt checks, at most | How |
|---|---|---|
| P | 0 | none |
| P+ | 2 | automatic, after call 1 and after call 2; call 3 (if reached) is the final answer, unchecked inside the attempt |
| T | 2 | only by the model's own `window_check_draft` calls in the two tool rounds; every read call takes one of those rounds; the MG-1101 final turn (no tools) writes the answer |

At most **one tool call per turn** in T (parallel tool use off), so one turn holds at most one read or one check.
[engineering confirms] For each attempt in P+ and T the result file records whether the final answer is byte-equal to
the last checked draft (descriptive, 4.4).

Primary contrast: **T vs P+**. Both have the validator and the same call cap and check maximum, so the difference is
read access to the song, deciding when to check, and the tool loop's turn structure (reads use check turns; T's final
answer comes after the last check). Key secondary contrasts: P+ vs P and T vs P.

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
| Tool turns | N = 3 provider calls per attempt in P+ and T, the MG-1101 final turn included. The `--tool-turns` value that gives exactly 3 is fixed at freeze from a recorded mock run of both arms that shows the call count, and that value and the run's log hash are quoted here (b54 m7) [engineering confirms] |
| Tool calls per turn | 1 (parallel tool use off) [engineering confirms] |
| After a window exhausts its repairs | continue with the next window; the window stays empty and not accepted (2.2) [engineering confirms] |
| MG-1101 final turn | on |
| Per-song cap | C_a, one value per arm, set after the pilot by the rule of 6.2, on booked uncached-equivalent USD (b54 B1, m3) |
| Form | rung F16 (2.5) |
| Brief and seed | same per triple |

What the seed controls (b54 m8): the route takes no sampling seed for the model (temperature is the provider default
and the request carries no seed). The per-brief seed drives only the route's own seeded choices, if any, listed at
freeze from the route's code [engineering confirms]. If the list is empty, the pairing is by brief only, and the seed is
kept as a record field and for route-side determinism.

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
  prints only the operator fields listed below (L47, 10.2).
- **Operator fields** (the complete list, copied into Annex F; b54 M10): cell id, arm label, attempt number, exit code,
  elapsed time, key index, and the running spend total of the whole block (all arms summed). Nothing else.
- **Result-only fields** (never in the operator log, driver output or trigger script output): per-song or per-arm cost,
  token counts, provider calls, tool calls, check calls, repair turns, cap-stop flags, window outcomes, acceptance
  counts, guard values and S2 flags. They go to result files only. The L47 grep test (10.2) covers every one of these
  names.
- A driver fault or a key switch is handled from operator fields only. A cap stop needs no operator action.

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
  analysis. The attribute rule A1 is also run between the pilot set and the main set; a pilot brief that hits a main
  brief is redrawn from the pilot stream's next value, as in 3.2 (b54 m9). The main set is the first **78** (1.3 x the n ceiling of 60) of the sealed pool in salt order; the study
  uses the first n of them. Unused briefs stay sealed for a later study and need a fresh overlap audit before any use.
- **Overlap:** attribute rule A1 against RC1, protocol O, M3, T1/T1b/T2/RR, A5 and the tuning prompts (sources
  S1-S8 of b14 4.1, holdout excluded) and the signature rule inside the pool both report 0, run by the qualified
  MG-1110 tool, twice, with byte-identical reports. **Every overlap audit finishes before the main set opens** (b54
  M6). The date and EST time of every audit run, and its report hash, are logged in the deviation log. No overlap
  audit is run after the main set opens unless a deviation entry says why; a flag it finds is not an exclusion (5.6).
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

If the **analysed** n of a contrast falls below 30 after operational missingness (5.6) (b54 m6): the paired t interval
is still reported, labelled "below the method minimum"; the bootstrap is not reported; no result category (5.5) is
assigned. Below 10 analysed pairs the contrast is descriptive only (counts, mean, range; no interval).

Pre-run probability of each result category of 5.5 (b54 M1). Normal approximation to the paired mean with SD_d known,
two-sided 95% t interval; computed from the planning values, not from data. The six categories are the exclusive
categories defined in 5.5; each row sums to 1 up to rounding.

| n, SD_d, h | True d | Above delta | Above 0 | Within +/- delta | Unresolved | Below 0 | Below delta |
|---|---|---|---|---|---|---|---|
| 60, 0.15, 0.039 | 0 | 0.000 | 0.023 | 0.780 | 0.175 | 0.023 | 0.000 |
| 60, 0.15, 0.039 | 0.0625 | 0.023 | 0.867 | 0.023 | 0.087 | 0.000 | 0.000 |
| 60, 0.20, 0.052 | 0 | 0.000 | 0.023 | 0.325 | 0.629 | 0.023 | 0.000 |
| 60, 0.20, 0.052 | 0.0625 | 0.023 | 0.640 | 0.020 | 0.317 | 0.000 | 0.000 |
| 60, 0.24, 0.062 | 0 | 0.000 | 0.023 | 0.013 | 0.942 | 0.023 | 0.000 |
| 60, 0.24, 0.062 | 0.0625 | 0.023 | 0.484 | 0.002 | 0.492 | 0.000 | 0.000 |
| 35, 0.15, 0.052 (two-arm high-price branch) | 0 | 0.000 | 0.021 | 0.335 | 0.623 | 0.021 | 0.000 |
| 35, 0.15, 0.052 | 0.0625 | 0.021 | 0.646 | 0.019 | 0.313 | 0.000 | 0.000 |

Reading: "above delta" is about 0.02 when the true difference equals delta; it is likely only when the true difference
is near 2 x delta (about 0.89 at d = 0.125, SD_d 0.15, n 60). That is why 5.5 now has the reachable categories "above
0" and "below 0". "Within +/- delta" is likely under d = 0 only when SD_d is near 0.15 or lower; at SD_d 0.24 the likely
category under d = 0 is "unresolved". These probabilities are stated so that an "unresolved" result is read as the
design's expected outcome at that noise level, not as a finding. The table is recomputed at the funded n with SD_plan
and SD_up of the pilot (6.3), by the same formula, and the recomputed rows are committed before the main set opens.

### 3.6 Budget arithmetic (400 USD) [pending owner decision 11] [^d11]

Planning prices: 4 and 20 USD per million input and output tokens (code constants; checked against the published
price of the pinned model at freeze, and the table recomputed if they differ). Mid assumptions (b19 2.9): first input
5000 tokens (T adds 1200 for tool definitions); 1200 output tokens per answer; each extra call adds the prior output
plus about 300 returned tokens, cumulatively (call k's input = call k-1's input + 1500); calls per attempt P 1, P+
1.5, T 2.5 (a half call is half the cost of the next call); attempts per window P 1.3, P+ 1.2, T 1.15.

Per-call cost = input x 4e-6 + 1200 x 20e-6 (0.024 USD output). Mid per song, recomputed with the same growth rule in
every arm (b54 M4):

- P: 1 call at 5000 input = 0.0440; x 1.3 x 16 = **0.915**.
- P+: 0.0440 + 0.5 x (6500 input: 0.0500) = 0.0690; x 1.2 x 16 = **1.325**.
- T: 0.0488 (6200) + 0.0548 (7700) + 0.5 x 0.0608 (9200) = 0.1340; x 1.15 x 16 = **2.466**.
- Triple **4.706**; P+ and T pair **3.791**. Low = 0.6 x mid, high = 2 x mid.

The draft's first version priced T at 2.25 (no context growth in T, growth in P+). That was inconsistent and is
withdrawn.

Split: 400 = 40 reserve (in-flight reservations and per-song cap overruns; never used to add briefs) + pilot (cap
**55**, 6.2) + main room, with a 10% allowance in the main room for provider-side and driver-fault reruns. All USD in
this section, in the caps and in the start rule are **booked, uncached-equivalent USD** (the price of every token at
the uncached rate; b54 m2, m3). Billed USD is never higher, so the plan is conservative; billed USD is reported
beside it (4.4).

| Price | Pilot USD (24 songs) | Main room USD | USD per triple incl. 10% (P+ and T pair) | n fit, 3 arms | n fit, 2 arms | Plan at that price | Planned spend excl. reserve |
|---|---|---|---|---|---|---|---|
| low | 23.8 | 336.2 | 3.106 (2.502) | 108 | 134 | 3 arms, n 60 | 210 |
| mid | 39.6 | 320.4 | 5.177 (4.170) | 61 | 76 | 3 arms, n 60 | 350 |
| high | 55.0 (cap binds after the minimum content, 6.2) | 305.0 | 10.353 (8.340) | 29 | 36 | 2 arms, n 35 | 347 |

"Plan at that price" gives the arms and the largest fundable n. The funded n is the smaller of that and n_needed of
T3'' (6.3); for example a pilot SD_plan of 0.15 at df 10 gives SD_up 0.215 and n_needed 50. Planned spend is then lower
than the last column.

Check of the mid row: pilot = 6 x 4.706 + 3 x 3.791 = 28.24 + 11.37 = 39.61; main room = 400 - 40 - 39.6 = 320.4;
320.4 / 5.177 = 61.9, so 61; 320.4 / 4.170 = 76.8, so 76; spend 60 x 5.177 + 39.6 = 350.2. Low row: 336.2 / 3.106 =
108.2; spend 60 x 3.106 + 23.8 = 210.2. High row: the full pilot would cost 79.2, above the cap; the cap binds after the
minimum content (3 triples then 3 retest pairs: 3 x 9.412 + 3 x 7.582 = 50.98) and part of triple 4; 305.0 / 8.340 =
36.6, so 36, rounded down to a multiple of 5 = 35 (6.3); spend 35 x 8.340 + 55 = 346.9. n fit 3 arms is 29 < 40, so
the high branch is two arms. The first version's low n fit of 114 was a rounding slip (113.86 is 113); it is superseded
by the recomputed 108.

Margin at the mid price: n fit 3 arms is 61 against n 60, a margin of 1 triple. A pre-pilot cost 2% above mid
assumptions leaves n fit at 60; a cost about 3% above mid (pilot and main both scaled) moves it below 60 (n then = 55
by the multiple-of-5 rule, still three arms). Stated, not changed.

b19's "n 39: 356" did not apply the multiple-of-5 rounding; this draft rounds n down to fit (6.3).

The 0 USD local Qwen pre-pilot (6.1) replaces the call and token assumptions with counts before any paid send. Only
the pinned model's prices are applied to those counts; Qwen outcomes are never shown or used.

### 3.7 Stopping rules

- **No stopping on results.** There is no interim analysis. Nobody computes Y, S2 or any guard value before the main
  block ends.
- **Per song:** the arm's cap C_a (6.2) stops a song. Windows not reached are outside the primary's denominator
  (4.2); the window whose first attempt the cap cut is reached and not accepted. Cap stops are counted per arm and
  handled by the cap-stop rule of 5.2 (b54 B1).
- **Per triple (one rule for funding and starting; b54 m2):** the driver starts a triple only if (a) the remaining
  main room covers the funding cost of one triple, 1.1 x (u_P + u_P+ + u_T) (1.1 x (u_P+ + u_T) in the two-arm
  fallback; u_a from 6.3), and (b) the remaining main room plus the unused reserve covers the sum of the caps C_a of
  that triple's arms. By construction of n (6.3) and of the caps (6.2: the caps of one triple sum to at most the 40 USD
  reserve), (a) and (b) hold for every funded triple at planned cost; they fail only after overruns. If either fails,
  the main block ends; the remaining triples are "not run (budget)".
- **Keys:** a spend refusal switches to the next key and reruns the refused song as the same cell (5.7). The main
  block ends only when every key refuses; triples not complete then are "not run (keys)".
- **Pilot:** stops when its 55 USD cap binds (6.2).
- **Driver fault:** the driver stops at the first unexpected exit; the run resumes only after a dated deviation entry
  (section 8). The driver is never replaced silently (L22). The faulted song earns one same-cell rerun (5.7).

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
- **Reached:** a window is reached when the first request of its first attempt was sent. Because the route continues
  after a window exhausts its repairs (2.2), every window is reached unless a cap stop or a provider-side halt ended
  the song earlier. R = the number of windows reached (1 to 16).
- **Y = A1 / R** (primary; b54 B2), where A1 = the number of windows accepted on the first attempt. A window whose
  first attempt was cut by a cap stop or halt is reached and not accepted. If R = 0 the song has no primary value and is
  operational missingness (5.6). R per song and its mean per arm are reported beside the primary.
- **Y16 = A1 / 16** is the named sensitivity (5.2): windows not reached count as not accepted.
- Planted check: a planted mock song whose window 5 fails its first attempt and both repairs must give R = 16, window 5
  not accepted, windows 6-16 written, and the oracle's Y and Y16 equal to their hand values (NE7, 10.2 L40). If the
  route halts instead, the pilot is blocked.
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
window order and section; each guard value; provider-side stop counts per arm and per class (5.7); cap stops per arm;
windows reached (R) per arm; per attempt in P+ and T, whether the final answer is byte-equal to the last checked draft
and the number of checks used (2.2); author-free brief strata counts (preset family, mode, tempo band, pattern).

These are descriptive only (b54 m11). No text in the results or the abstract claims an arm difference from any of
them; they are reported as tables of counts, means and ranges, and any sentence that compares arms on them is labelled
post hoc.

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
- Reachability check (0 USD, no outcome read; b54 M8): on 5 F16 mock fixture songs built to pass the structure check,
  each surviving guard's band must be met by at least one fixture. A guard whose band no F16 fixture can meet (for
  example a length or track-count band sealed for another form) is removed by rule and logged.
- Fallback rule if fewer than 3 guards survive (written now; b54 M8): a picker who has not read the tool list takes
  catalog metrics in ascending metric id order and keeps each one that (1) has a band in the same sealed source, (2)
  passes the static map and the dynamic check above, and (3) passes the reachability check, until 3 guards are held or
  the catalog is exhausted. No other choice is made. If fewer than 3 exist after that, S2 uses the guards held; if none,
  condition (5) of 4.3 is dropped and this is stated.
- If no song is acceptable in any arm (S2 at floor everywhere), S2 is reported as counts (e, f, g, h) with no interval.
- The surviving list, the fallback picks, all check outputs and the tool-text hashes are committed before the pilot.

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
4. **Y16 (b54 B2):** the primary contrast computed on Y16 = A1 / 16, same method as 5.1.
5. **Before any cap stop (b54 B1):** the primary contrast computed on A1' / R', where R' counts only windows whose
   first attempt ended before any cap stop in that song, and A1' the accepted ones among them (the window the cap cut
   is left out). Same method as 5.1.

**Cap-stop rule (b54 B1).** The number of cap stops per arm is reported beside the primary and beside each S1
contrast. If any arm has **more than 2 cap stops** in the main block, every interval that involves that arm is
reported with sensitivity 5 beside it and its result category (5.5) is **"not assigned"**. The intervals are still
reported.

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
- S2 gets **no result category** (b54 M2): delta is one window per song and has no meaning on the whole-song share.
  Only the interval and the table of pairs are reported.
- Because a cap stop makes a song not acceptable (4.3 condition 1), S2 is also shown on the pairs where neither song
  had a cap stop, with the number of pairs dropped per arm (b54 B1).

### 5.4 Multiplicity

- One primary. Three key-secondary intervals (S1 two, S2 one). Four 95% intervals in all, reported unadjusted and
  labelled so; the paper says family-wise coverage is not controlled.
- No other variable gets an interval. Descriptive tables carry counts, means and ranges only (b15 F18).
- The abstract cites only the primary, S1 and S2, as estimates with intervals.
- **Two-arm fallback (written now; b54 m10):** S1 does not exist. One primary (T vs P+ on Y) and one key secondary
  (S2, T vs P+): two 95% intervals, reported unadjusted and labelled so. The abstract cites only these two. The title
  becomes "an exploratory paired two-arm comparison". Sensitivities 5.2 items 1, 2, 4 and 5 apply; item 3 is read as
  "complete P+/T pairs". The result categories of 5.5 apply to the primary only.

### 5.5 Abstract and results wording

- Abstract: "the difference was X (95% CI a to b)". No verdict words.
- Results text only, for the primary and the two S1 intervals (not S2, 5.3), one category per interval. The categories
  are exclusive and cover every interval (b54 M1), with L and U the lower and upper limits and delta = 0.0625:
  - "above delta": L > delta;
  - "above 0": 0 < L <= delta;
  - "below delta": U < -delta;
  - "below 0": -delta <= U < 0;
  - "within plus or minus delta": L <= 0 <= U and -delta < L and U < delta (stricter than a 5% TOST; stated);
  - "unresolved": otherwise (the interval includes 0 and reaches past -delta or +delta). When only one limit lies
    inside (-delta, delta), the text may add the one-sided statement "the interval excludes a change of delta or more
    in this direction" for that limit.
- The pre-run probability of each category under the planning values is in 3.5 and is quoted beside the result.
- A category is "not assigned" when the cap-stop rule (5.2) or the analysed-n rule (3.5) says so.
- No "lower" wording for an arm when provider-side stops explain the difference (5.7).

### 5.6 Exclusions

- **Briefs:** a brief is excluded only for a hard overlap flag found after the root seal (b14 4.7) **by an audit that
  finished before the main set opened** (3.3; b54 M6). It is logged and not replaced. A flag found by any audit after
  the main set opens is not an exclusion: the brief stays in the primary, and the primary is also shown without the
  flagged briefs as a labelled sensitivity. No brief is excluded for its outcome.
- **Songs:** no song is excluded for its outcome. A cap stop, a model-side halt, a loop-limit stop or a refusal in
  content is an outcome.
- **Pilot songs** never enter the analysis.
- **Operational missingness:** a triple member missing for budget, keys or a driver fault that is not resolved by a
  same-cell rerun is "not run" with its reason. A song with R = 0 (4.2) is also operational missingness. The primary
  uses every brief with both P+ and T present; S1 uses the pairs present for that contrast. Every intended triple is
  listed with its status. If an analysed n falls below 30, the rule of 3.5 applies.

### 5.7 Provider-side stops and the rerun-once rule [pending owner decision 9] [^d9]

- A frozen classifier (part of NE5', tested on planted logs before the pilot) reads each wire log. **Provider-side:**
  transport error, HTTP overload or server error, spend or credit refusal, and a timeout or `uncertain` request that
  meets the bound below. **Model-side:** invalid answer, loop limit, refusal in content, and a timeout or `uncertain`
  request that does not meet the bound.
- **Timeout and `uncertain` bound (b54 M7):** a timeout or `uncertain` request is provider-side only when (a) no output
  token of that request was streamed, or (b) it ended before B seconds from the send. B is a constant fixed at freeze
  (proposed 20 s) and quoted in Annex F. Before the main set opens it is checked against the median elapsed time per
  provider call over all pilot songs, computed by the trigger script (not per arm, no outcome); if that median is below
  2 x B, B is set to
  half the median by a deviation entry before the main set opens, and never changed after.
  Otherwise it is model-side: the song is scored as reached, with no rerun. The classifier's planted tests include one
  case on each side of the bound.
- Provider-side halts are reported per arm and per class (transport, overload, timeout, `uncertain`, spend) beside the
  primary; attempt-1 ITT (5.2 item 2) is the named sensitivity.
- **Driver faults (b54 m12):** a song stopped by the driver's own fault (an unexpected exit that is neither
  provider-side nor model-side) earns **one** same-cell rerun as attempt 2, after the dated deviation entry of 3.7. The
  attempt-1 log is kept. If attempt 2 also has a driver fault, the cell is "not run (driver)". Driver-fault reruns are
  counted per arm and included in the attempt-1 ITT sensitivity like provider-side reruns.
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

### 6.2 Paid pilot (cap 55 USD)

6 pilot briefs x 3 arms, plus a same-brief, same-seed retest of P+ and T on the first 3 pilot briefs (24 songs).
**Pilot order (b54 M3):** triples 1-3 (arm order by the rotation), then the 3 retest pairs, then triples 4-6. This puts
the **minimum content** first: 3 complete triples and 3 retest pairs. If the 55 USD cap binds, the pilot stops and
triggers use completed songs only. Minimum content per trigger: T1'' needs at least 3 completed songs per arm; T3''
needs 3 complete triples and 3 retest pairs; T4'' needs 3 complete T/P+ pairs. If the cap binds before the minimum
content is complete, those triggers are unknown, and unknown is not met. At the planning high price the minimum content
costs 50.98, inside the cap (3.6). The pilot cap was raised from 50 to 55 for this reason; the 5 USD comes from the
main room, not the reserve.

Per-song cap rule (b54 B1; set after the pilot, before the main set opens; one value per arm):

- For each arm a, fit a log-normal to the booked uncached-equivalent USD of that arm's completed pilot songs (6 to 9
  songs): mean and SD of log cost, with the SD replaced by its 80% two-sided upper confidence limit (b54 m4 rule).
- Q_a = the 95th percentile of that fitted log-normal.
- **C_a = min(W_a, max(F_a, 2 x Q_a))**: multiplier k = 2; floor F_a = 2 x the arm's pre-pilot priced mean song cost
  (6.1); ceiling W_a = the arm's worst case from the FS-A dry run (a cap above W_a can never bind).
- If C_P + C_P+ + C_T (or C_P+ + C_T in the two-arm fallback) exceeds the 40 USD reserve, every C_a is scaled down by
  the same factor until the sum is 40, and the factor is reported.
- C_a are written in a deviation entry with their inputs before the main set opens. They are a safety stop, not a
  treatment. Spend is unequal by design and reported (b15 F10). The cap-stop rule of 5.2 makes the result "not
  assigned" for an arm with more than 2 cap stops.

For the pilot itself, the per-song cap of arm a is W_a from the FS-A dry run.

### 6.3 Triggers (the script shows no per-arm mean and no sign)

- **T1'' cost (one rule with the start rule of 3.7; b54 m2):** u_a = the larger of the arm's pilot mean and its
  pre-pilot priced mean song cost, in booked uncached-equivalent USD. Funding cost per triple = 1.1 x (u_P + u_P+ +
  u_T); per pair = 1.1 x (u_P+ + u_T). Main room = 400 - 40 - actual pilot spend. n_fit3 and n_fit2 = main room /
  funding cost, rounded down. Met for three arms if n_fit3 >= 40; else met for two arms (P+, T) if n_fit2 >= 35; else
  not met.
- **T2'' technical:** at most 2 provider-side halts per arm after reruns; no unresolved `uncertain` request.
- **T3'' noise (b54 m4, m5):**
  - SD_pair = pooled SD of the pilot paired differences T - P+ and P+ - P over complete triples (df = 2 x (triples -
    1), 10 with 6 triples).
  - SD_rt = retest SD: s_r^2 = sum over the retest pairs of (Y_first - Y_retest)^2 / (2 k), pooled over P+ and T (k = 6
    pairs, df 6). It estimates the within-brief noise of one song's Y. A paired difference of two arms carries that
    noise twice, so it implies a paired-difference SD of at least sqrt(2) x s_r even with no brief-by-arm effect.
  - SD_plan = max(SD_pair, sqrt(2) x s_r). The larger is taken on purpose: SD_pair from 6 briefs can understate, and the
    retest bound is a floor for it.
  - Inflation: SD_plan is replaced by its 80% two-sided upper confidence limit, SD_plan x sqrt(df / chi2(0.10, df)),
    with the df of the SD taken (factor 1.43 at df 10, 1.76 at df 5). This replaces the fixed 1.25. Call it SD_up.
  - n_needed = smallest n with h = t(0.975, n - 1) x SD_up / sqrt(n) <= 0.0625. Met if n_needed <= min(60, n_fit).
  - With this limit, the chance that the true SD_d is above SD_up is about 0.10 (the limit's one-sided level), so the
    chance that h exceeds delta at the funded n is about 0.10, ignoring the noise of the main-block SD; stated.
- **T4'' informative:** at least 0.3 of the pilot T - P+ pairs have d not equal to 0 (shown as a count only).
- **T5'' readiness:** every row in 10.1 recorded pass on the qualified release; pool sealed; overlap 0; the L39 and
  L40 checks of 10.2 pass.
- **Decision:** all met -> fund **n = min(n_needed rounded up to a multiple of 5, n_fit rounded down to a multiple of
  5, 60)**, three arms if T1'' is met for three, else two. Unknown is not met. The owner accepts or releases. Only n,
  the two-arm fallback, the per-arm caps C_a (6.2), the bound B (5.7, only by its stated rule) and the recomputed
  probability table of 3.5 may change after the pilot (b54 m1). Each is written in a deviation entry before the main
  set opens.
- The trigger script prints per-arm costs, SDs without sign and process fields. Per-arm pilot cost is shown because
  T1'' needs it; the pilot never enters the analysis.

---

## 7. Outcome-blind rules

1. This protocol, the analysis code (by hash), the oracle commit, the guard list and the field map are frozen before
   the first paid pilot send.
2. Pilot and trigger scripts print counts, SDs without sign, costs and process fields only. No per-arm mean, no
   direction.
3. The analyst sees no per-arm value, brief text, per-brief attribute or seed until the main block ends and its end
   record (spend, count of triples, status list) is committed.
4. The operator log and every driver message print the operator fields of 2.7 only (L47). The result-only fields of
   2.7 (including per-song cost, calls, repairs, check calls and cap-stop flags) go only to result files, which nobody
   reads before the end record.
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
N); MG-1101; MG-1128 (plan limit and observability); NE5' (acceptance oracle for Y = A1 / R, Y16 and S2, R per song,
provider-side classifier with the timeout bound B, goldens, planted failures); NE6' (order file with rotation, triple
driver, per-arm caps C_a on booked uncached-equivalent USD, the one start rule of 3.7, rerun-once rule for provider-side
halts and driver faults, own-PID checks, operator-field-only log, empty spend read stops and never ends the block);
C10/NE7 qualification on mock and local Qwen for all three arms, including the planted failing window of 4.2.

Engineering confirmations (each marked [engineering confirms] in the text; all block the pilot): the route continues
after a window exhausts its repairs (2.2); one tool call per turn in T (2.2, 2.3); the `--tool-turns` value that gives
N = 3 with the MG-1101 final turn, from a recorded mock run (2.3); the list of route choices the per-brief seed drives
(2.3).
Blocks the analysis only: MG-1129 / ST-M10 (true method 10 with the §36 goldens).

Research: NR1' (grid, draws, seal), NR2' (guard source and zero-overlap check), NR3' (F16 rung frozen), NR5'
(amendments A and B). [pending owner decision 10] [^d10]

Ids for FS-A..FS-D, NE5', NE6' are the lead's allocation; none is written here.

### 10.2 Study-readiness lessons (b40 flagged; each must be met before the pilot)

| Lesson | What went wrong in RC1-era lines | How this protocol meets it | Check at freeze |
|---|---|---|---|
| **L22** | Driver pins were replaced after protocols froze (T1b, T2) | Every driver and script is pinned by sha256 in the protocol's pin table; any change only by a dated deviation entry (section 8); no silent replacement (3.7) | Pin table filled; sha256 of each pinned file recomputed equal at the first pilot send |
| **L39** | A registered arm pair was equal by construction on the build (E31 B = C) | T5'' requires, on the exact study build: (a) the C7 hash test shows the arms differ only in the tools list, the T-only sentence and the P+ feedback turns; (b) a planted rejected draft makes P+ send at least one feedback turn and P send none; (c) T requests carry the 6 tool definitions and P and P+ requests carry 0; (d) a planted change of one character fails (a) | The four outputs committed with the build sha256 |
| **L40** | A primary's command was missing on the frozen build (E31 `album links`) | NE7 runs every arm end to end on mock and on local Qwen through the NE5' oracle on the exact study build; every field of Annex F and every S2 input is non-null in every run; the oracle exits 0 on each. NE7 also runs the planted failing window of 4.2 in every arm: the route must continue, R = 16, and the oracle's Y and Y16 must equal their hand values | Qualification log, field-presence report and planted-window report committed; a missing field or a halting route blocks |
| **L47** | The operator log printed result fields next to process fields | The operator log, driver output and trigger scripts print the operator fields of 2.7 only (7.4); a planted test greps them for every result field name of Annex F and every result-only name of 2.7 (cost, tokens, calls, tool calls, check calls, repairs, cap stop, acceptance, guard, S2) and must find 0 | Grep test output committed |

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
| F8 | major | N = 3 in P+ and T, repairs 2 in all; at most 2 checks per attempt in both, one tool call per turn (revised for b54 M5); tokens and check calls per arm (2.2, 2.3, 4.4) |
| F9 | major | Frozen classifier, rerun once, attempt-1 ITT sensitivity, no "lower" wording (5.7, 5.2, 5.5) |
| F10 | major | Per-arm caps C_a from the pilot (revised for b54 B1), unequal spend reported, cost per accepted window (6.2, 4.4) |
| F11 | major | One frozen command list including effort, critique 0, temperature (2.3) |
| F12 | minor | Cache tokens and cost with and without cache credit (4.4) |
| F13 | minor | Failures by window order and section (4.4) |
| F14 | major | delta = 0.0625; six exclusive categories with pre-run probabilities (revised for b54 M1); n sized for h <= delta (1.4, 3.5, 5.5) |
| F15 | major | Sign-free triggers on paired-difference SD, retest SD of P+ and T, non-zero share (6.3) |
| F16 | minor | Method 10 in full with goldens; method 8 beside it (5.3) |
| F17 | minor | Exploratory; intervals only; no verdict words in the abstract (1.2, 5.5) |
| F18 | minor | One primary, two key secondaries, rest descriptive (5.4) |
| F19 | minor | HL dropped; paired mean, ties kept (5.1) |
| F20 | major | Grid-drawn briefs, no authored text, custodian and salt (3.2, 3.3) |
| F21 | major | Four limits in the title; Qwen never pooled (1.1, 1.5) |
| F22 | major | 0 USD pre-pilot replaces assumptions; pilot cap 55 with minimum content first (6.1, 6.2) |
| F23 | minor | Only n, the fallback, the caps C_a, the bound B and the probability table change after the pilot, each by a dated entry; pilot briefs from a separate stream with A1 against the main set (2.5, 3.3, 6.3) |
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

## 12. Freeze checklist (all ticked before the protocol is frozen; items 9-14 and 16-18 before the first paid send)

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
- [ ] 15. Independent statistics reviewer named and their comments on sections 3-7 and Annexes F and G committed with
      dispositions (if decision 2 takes the recommended option).
- [ ] 16. Protocol sha256 posted on a public timestamped registry; URL and time in the deviation log (if decision 2
      takes the recommended option).
- [ ] 17. The four [engineering confirms] items answered in writing by engineering on the study build (10.1).
- [ ] 18. Timeout bound B and the operator-field list fixed in Annex F; every overlap audit run logged with date and
      report hash.

---

## 13. Pending markers in this draft

| Marker | Where | Recommended (in text) |
|---|---|---|
| [pending owner decision 1] | 1.1, 2.1 | Three arms P, P+, T; primary T vs P+; two-arm P+/T fallback |
| [pending owner decision 2] | 1.2 | Exploratory; private timestamped commit plus public posting of the protocol sha256 before the pilot; independent statistics reviewer named and reading before freeze |
| [pending owner decision 3] | 3.3 | PM-started fresh custodian session; PM holds the salt; seal about 215 |
| [pending owner decision 6] | 1.1, 2.3, 4.2 | Newest Opus by id, effort low, oracle values primary |
| [pending owner decision 7] | 2.3 | `--context none` in all arms |
| [pending owner decision 8] | 5.8 | Optional owner session, labelled; volunteers removed |
| [pending owner decision 9] | 5.7 | Rerun once as the same cell |
| [pending owner decision 10] | 1.2, 10.1 | Seal amendments A and B now, money later |
| [pending owner decision 11] | 3.6 | New dated 400 USD cap and new keys, split as in 3.6 |

---

## 14. Red-team dispositions (b54)

b54 raised 2 blockers, 10 majors and 13 minors (25). Dispositions: **23 fixed, 2 fixed in text with an open
dependency (B2, M5: the route behaviour they require waits on [engineering confirms]), 0 deferred, 0 rejected.** One
part of M9 (which registration option is used) stays with owner decision 2; the recommended option now adopts b54's
fix.

| Finding | Disposition | Where |
|---|---|---|
| B1 shared cap biased against T | Fixed: per-arm caps C_a = min(W_a, max(F_a, 2 x Q_a)), Q_a the 95th percentile of a log-normal fit to the arm's pilot costs with an upper-limit SD, floor F_a = 2 x pre-pilot mean, ceiling W_a; caps on booked uncached-equivalent USD; pre-registered sensitivity on windows reached before any cap stop; more than 2 cap stops in an arm makes the category "not assigned"; S2 also shown without capped pairs | 2.3, 3.7, 5.2 items 5 and cap-stop rule, 5.3, 6.2 |
| B2 first attempt not isolated from later failures | Fixed in text, open dependency: the route must continue after a window exhausts its repairs [engineering confirms]; primary Y = A1 / R (windows reached), Y16 = A1 / 16 as sensitivity; R reported; planted failing-window check in NE7 blocks the pilot if the route halts | 2.2, 2.3, 4.2, 5.2 item 4, 10.1, 10.2 L40 |
| M1 categories almost unreachable | Fixed both ways: six exclusive categories including the reachable "above 0" and "below 0"; pre-run probability of every category under d = 0 and d = delta at SD_d 0.15, 0.20, 0.24 (n 60) and the two-arm branch (n 35); recomputed at the funded n before the main set opens | 3.5, 5.5 |
| M2 delta applied to S2 | Fixed: categories apply to the primary and S1 only; S2 gets the interval and the table of pairs | 1.4, 5.3, 5.5 |
| M3 high-price pilot breaks the funding rule | Fixed: pilot order puts the minimum content (3 triples, then 3 retest pairs) first; minimum content stated per trigger; pilot cap 55 (minimum content costs 50.98 at the high price); high row corrected to pilot 55, n fit 29 / 36, two arms n 35 | 3.6, 3.7, 6.2 |
| M4 T cost arithmetic | Fixed: T recomputed with the same cumulative growth as P+ (2.466; triple 4.706); table recomputed (low 108/134, mid 61/76, high 29/36); low slip 114 -> 113 noted and superseded; mid margin of 1 triple stated | 3.6 |
| M5 unequal check opportunities | Fixed in text, open dependency: at most 2 in-attempt checks in P+ and in T, stated per arm; one tool call per turn in T [engineering confirms]; byte-equality of final answer to last checked draft recorded; turn-structure difference named in the primary's label and 1.5 | 1.4, 1.5, 2.2, 2.3, 4.4 |
| M6 post-seal exclusion forking path | Fixed: all overlap audits finish before the main set opens and are logged with date and hash; a later flag is not an exclusion, only a labelled sensitivity | 3.3, 5.6, 12 item 18 |
| M7 timeouts caused by model behaviour | Fixed: timeout or `uncertain` is provider-side only with no streamed output token or an end before bound B (20 s proposed, checked once against the pilot's median call time); otherwise model-side, no rerun; halts per arm and class reported; attempt-1 ITT kept | 5.7 |
| M8 guard picker rule not written | Fixed: fallback rule written (ascending metric id, same sealed band source, passes static, dynamic and reachability checks); reachability check on F16 mock fixtures; S2-at-floor rule | 4.5 |
| M9 private commit is weak | Fixed as the recommended option of decision 2: public posting of the protocol sha256 before the pilot; independent statistics reviewer named and reading before freeze; the owner decision 2 marker stays | 1.2, 12 items 15-16, 13, [^d2] |
| M10 process fields leak outcomes | Fixed: complete operator-field list; named result-only fields; L47 grep test extended to them | 2.7, 7.4, 10.2 L47 |
| m1 C not in the post-pilot change list | Fixed: C_a, B and the probability table added, each by a dated entry | 6.3, 10.3 F23 |
| m2 start rule vs funding rule | Fixed: one rule from u_a for funding and starting, caps bounded by the reserve; booked USD named | 3.6, 3.7, 6.3 T1'' |
| m3 cache credit makes cost order-dependent | Fixed: caps, funding and start rule on booked uncached-equivalent USD | 2.3, 3.6, 6.2 |
| m4 pilot SD too noisy for 1.25 x | Fixed: 80% two-sided upper confidence limit of the SD replaces 1.25 (factor 1.43 at df 10); remaining chance h > delta stated | 6.3 T3'' |
| m5 retest SD vs paired SD | Fixed: computation of the retest SD given; sqrt(2) x s_r used as the floor for the paired SD and the reason for taking the larger stated | 6.3 T3'' |
| m6 analysed n below 30 | Fixed: t interval labelled below minimum, no bootstrap, no category; below 10 descriptive only | 3.5, 5.6 |
| m7 `--tool-turns` conditional | Fixed: value fixed at freeze from a recorded mock run and quoted [engineering confirms] | 2.3 |
| m8 what the seed controls | Fixed: the seed drives only listed route choices; if none, pairing is by brief only [engineering confirms the list] | 2.3 |
| m9 pilot vs main overlap | Fixed: A1 run between pilot and main sets; pilot redraw rule | 3.3 |
| m10 two-arm fallback abstract | Fixed: two-arm versions of 5.4 and 5.5 written | 5.4 |
| m11 descriptive comparisons | Fixed: no text claim of an arm difference from descriptive variables; any such sentence labelled post hoc | 4.4 |
| m12 driver-fault reruns | Fixed: one same-cell rerun after a deviation entry; a second fault makes the cell "not run (driver)"; counted in the attempt-1 ITT sensitivity | 3.7, 5.7 |
| m13 z in the confirmatory footnote | Fixed: t-based n = 48 given beside the z figure; 50 either way | [^conf] |

Not fixable inside this draft: the four [engineering confirms] items (route continues after exhausted repairs, one
tool call per turn, the `--tool-turns` value, the seed's role) depend on engineering's route; the pilot is blocked
until each is confirmed (12 item 17). If engineering cannot make the route continue, B2's fallback is to keep Y = A1 /
R, which then also excludes the windows after a halt; the protocol would need a material deviation entry before freeze
stating that R then depends on repair outcomes.

---

[^d1]: Decision 1 alternatives. B: two arms only (P+, T) from the start, at a larger n (about 78 at the mid price with a
    P+/T-only pilot, recomputed in revision 2; the interval narrows by about 12% versus 60, and the P+ vs P and T vs P contrasts are lost; S1 is dropped and the
    title becomes "an exploratory paired two-arm comparison"). C: return to the earlier H2/H3 scoped-editing question;
    this protocol would then not be used.
[^d2]: Decision 2 alternatives. The recommended option (A, revised for b54 M9) is exploratory, with the private
    commit, a public posting of the protocol's sha256 before the pilot, and the reviewer named and reading before
    freeze. A0 (the first draft's option): private commit only, reviewer named later; b54 M9 rates it weak because the
    timestamp cannot be checked from outside. B: exploratory, plus a public registration (for example OSF) of this
    exact text, not only its hash, before the pilot; nothing else changes. C: confirmatory, registered publicly before
    the pilot with a named reviewer; see footnote [^conf].
[^conf]: Confirmatory alternative (decision 2C only). Hypothesis H1: mean d = Y_T - Y_P+ > 0. Test: one-sided paired t
    at alpha = 0.025 (equivalent to the lower 95% two-sided limit > 0). Power 0.80 at a true difference of 0.0625 and
    SD_d = 0.15: the z approximation gives (1.960 + 0.842)^2 x 0.15^2 / 0.0625^2 = 45.2; the t-based iteration
    (t(0.975, n - 1) + t(0.80, n - 1))^2 x 5.76 <= n gives n = 48 (b54 m13); so 50 (multiple of 5) either way; S1 and S2 then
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
[^d11]: Decision 11 alternatives. B: a smaller first cap for the pilot only (55 USD plus the 40 reserve), the rest
    approved after the triggers. C: defer the study.
