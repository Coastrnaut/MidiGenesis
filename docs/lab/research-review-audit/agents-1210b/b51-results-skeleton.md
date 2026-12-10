# b51: outcome-free results skeleton (RC1 slots A-J, 42 entries, paid lines, post-RC1 lines)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent or committed. No
existing file was edited. No sealed-set path was opened, listed or searched.

**Outcome-blind.** This file gives no RC1 or post-RC1 outcome. It holds no status, estimate, interval, p, count or
cost taken from a result. Every value is a `{slot}` placeholder. It does not read rulings sections after §51. A T2
result recorded later (rulings §55) was not opened, and nothing here depends on it.

**Purpose.** After T6, filling Section 6 and its tables should need no new writing choice. For each slot, entry and
line this file gives:
- the possible verdicts;
- one fixed sentence for each verdict;
- the field that fills each placeholder;
- the table the row goes in;
- the rounding rule;
- the label.

Post-RC1 lines are kept apart in Part 6.

**Sources read.**
- docs/lab/paper/manuscript.md: slots A-J and Table 11.
- scripts/experiments/multiplicity_registry.json: 42 entries and 33 families.
- docs/lab/round6/experiments-r6.md: conventions, index and primaries.
- rulings-2026-12-10.md §34-§51.
- agents-1210b: b4, b27 (README and script), b31 (README and script), b39 (`o_analysis.py`; there is no README), b38,
  b40, b41 (README), b46.

Also read, to keep keys consistent:
- rev11-fill-sheets.md (FS): templates, status mapping 1.1a and Holm step 1.7.
- rc1-fill-crosswalk.md (CW).
- paper/v2/decision-rules.md (DR).
- paper/v2/placeholders.md (PH): field tokens.
- technical-report.md §7.2 (TR).

b45 does not exist; nothing from it is used.

This file does not replace the FS sheets. FS keeps the per-entry template, deviations and disclosures. This file adds
the verdict branch: which sentence the FS template becomes for each possible result.

---

## 1. Common rules

### 1.1 Field keys

Token names follow PH. Each path is checked against the implemented JSON before it is used (PH README step 2). If a
name differs, the implemented name is used and logged; the meaning does not change.

| Key | Field (source) | Used for |
|---|---|---|
| `{outcome}` | `E##.result.outcome`: support, null, contrary, not_estimable or not_run (RJ) | branch choice (1.3) |
| `{reason}` | `E##.result.outcome_reason` (RJ) | NE and NR sentences |
| `{est}` | `E##.result.primary.estimate` | estimate |
| `{lo}`, `{hi}` | `E##.result.primary.ci_low`, `.ci_high` | interval |
| `{p}` | `E##.result.primary.raw_p`; for E03 and E59, the entry p (largest of 5 or 3) | raw p |
| `{n}` | `E##.result.n` (distinct units) | n |
| `{n_reg}` | registered n (experiments-r6.md entry "Units") | denominator |
| `{mde}` | `E##.result.mde` | MDE at the achieved n |
| `{viol}` | `E##.result.violations` (count and named items) | checks |
| `{cov}` | `E##.result.coverage` | NE sentences, TR 7.1 |
| `{p17}` | FS 1.7 output: `studio stats adjust` (Holm) over the 17 primaries in TR order, not_run and not_estimable at p = 1 | main text Holm |
| `{pfam}` | `family_table.<F>.members.<E>.holm_p` (R6-242) | TR 7.2 only (DR O-1/O-2) |
| `{mfam}` | `family_table.<F>.m` | TR 7.2 only |
| `{e39}` | `E39.result.labels.<E>`: robust, mixed or fragile | TR 7.2 (M-2); Table R3 column |
| `{e26}` | `E26.result.differing_entries` contains E## (yes or no) | TR 7.2 (M-3) |
| `{fb}` | fallback method named in the result's deviations.md, or "none" | M-1 sentence |
| `{dev}` | deviation ids from FS plus the "+ new" field | every row |
| `{g_comp}`, `{g_agree}` | FS guard fields "guard check computed", "agrees" (E10, E15, E59) | guard sentence |

### 1.2 Labels (never pooled across labels)

| Code | Label written in the row | Applies to |
|---|---|---|
| L-CF | "registered confirmatory family {F} (Holm); reported as exploratory (owner, 2026-12-09)" | the 17 primaries |
| L-SE | "registered exploratory secondary, BH q = 0.05 within {E}:exploratory" | secondaries of the 16 entries with a family (registry governs over experiments-r6.md "Holm within the entry", rulings §46) |
| L-NF | "registered, no family: observed / product test / exploratory association" (per entry, Part 4) | checks, censuses, by_construction, reanalyses |
| L-PS | "registered paid supplement, own family m = 3; reported as exploratory" | stage 2 C vs A, B, D |
| L-PD | "RP-031, exploratory, descriptive, no test by protocol" | RP-031 |
| L-UX | "RC1 exploratory supplement (item 36), not registered, never pooled into a registered estimate" | R-1..R-6 |
| L-P | "post-RC1, exploratory; not RC1, not evidence of record" plus the line's own label (Part 6) | T1, T1b, T2, RR, O, O-min, plan16k, E32 lines 2-3 |
| L-NR | "was not run ({code})" / "was not estimable ({reason})"; "keeps p = 1 in Holm" for primaries | any NE or NR row |

Rules:
- No sentence mixes rows from two labels.
- No estimate is computed over rows from two labels.
- The pooled T1 + RR-1 row is the one pooled row the protocol registers, and it stays inside L-P (Part 6.4).

### 1.3 Verdict codes for the 17 contrasts

The branch comes from `{outcome}` first, then from `{p17}`. No judgement step.

| Code | Condition | Main-text sentence (Table R3 note) |
|---|---|---|
| V-DH | outcome support and `{p17}` < 0.05 | "{E} ({short}): in this exploratory run {dir}: {est} [{lo}, {hi}], n = {n} of {n_reg}; raw p {p} (exploratory, unadjusted); this held after Holm across the 17 primaries (Holm-adjusted p {p17}, m = 17, exploratory). MDE at the achieved n: {mde}." |
| V-DR | outcome support and `{p17}` >= 0.05 | "{E} ({short}): {dir} at raw p {p} (exploratory, unadjusted): {est} [{lo}, {hi}], n = {n} of {n_reg}; it did not hold after Holm across the 17 primaries (Holm-adjusted p {p17}, m = 17, exploratory). MDE at the achieved n: {mde}." |
| V-ND | outcome null and `{p}` >= 0.05 | "{E} ({short}): {metric} was not distinguished from {ref} at the stated MDE ({mde}): {est} [{lo}, {hi}], n = {n} of {n_reg}; raw p {p} (exploratory, unadjusted); Holm-adjusted p {p17} (m = 17, exploratory)." |
| V-NT | outcome null and `{p}` < 0.05 (a second registered condition failed) | "{E} ({short}): {dir} at raw p {p} (exploratory, unadjusted), but the registered condition {cond2} was not met ({cond2_val}; threshold {cond2_thr}): {est} [{lo}, {hi}], n = {n} of {n_reg}; Holm-adjusted p {p17} (m = 17, exploratory)." |
| V-OP | outcome contrary | "{E} ({short}): {metric} lay opposite to the registered direction ({opp}): {est} [{lo}, {hi}], n = {n} of {n_reg}; raw p {p} (exploratory, unadjusted); Holm-adjusted p {p17} (m = 17, exploratory)." |
| V-NE | outcome not_estimable | "{E} ({short}) was not estimable ({reason}); it keeps p = 1 in Holm (m = 17). Coverage: {cov}." |
| V-NR | outcome not_run | "{E} ({short}) was not run ({reason}); it keeps p = 1 in Holm (m = 17)." |

Modifiers, appended in this order:
- **M-FB (fallback used):** "The runner refused the registered first method; the pre-named fallback {fb} was used (deviation {dev})."
  - If `{fb}` is `descriptive`, delete the p clauses and write instead: "has no p (descriptive fallback) and keeps p = 1 in Holm".
- **M-G (guard; E10, E59):** if `{g_comp}` is no, or `{g_agree}` is no:
  - replace `{dir}` or `{opp}` by "{metric}: {est} [{lo}, {hi}]";
  - append "No direction reading is given (guard check computed: {g_comp}; agrees: {g_agree})."
  - V-ND keeps its wording, because it reads no direction.
- **Threshold rule (MS 6.1):** if `{p}`, `{p17}`, `{lo}`, `{hi}` or `{est}` rounds onto a decision threshold, write
  "(at the threshold; {value to 6 decimals})" beside it.
  - Thresholds: 0.05, 0.8, 0.9, 0.1, 0.02, 0.75, 0.5, 0, -0.15, 0.01.

Words never used in these rows (MS §9 item 18, DR O-5/O-6, FS 1.6):
- supports, confirms, proves, causes, improves;
- null, no effect, not distinguished (in NE and NR rows);
- "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory".

The registered category names go to TR 7.2 only, quoted as names.

**TR 7.2 row (not main text).** Fields: E; `{outcome}` quoted; `{p}`; `{pfam}` (m = `{mfam}`); predicate on `{pfam}`;
claim-table status; `{fb}`; `{e39}`; `{e26}`; DR rule (O-1..O-6, M-1..M-4); reason state change; grade (G-1, G-2).
These are filled by DR; this file adds no wording.

### 1.4 Verdict codes for checks, censuses, by_construction and reanalyses

| Code | Condition | Sentence |
|---|---|---|
| C-PASS | the registered pass rule (registry `support_rule`) holds on the result | "{E} ({short}): the registered check held: {qty} = {val} (rule: {rule}) over {n} {unit}." |
| C-FAIL | the rule does not hold | "{E} ({short}): the registered check did not hold: {qty} = {val} (rule: {rule}) over {n} {unit}; failing items: {viol}." |
| D-DESC | census or reanalysis with no pass rule | "{E} ({short}): {qty} = {val} over {n} {unit}." Add the interval if one is registered. |
| D-VOID | E44 or E46 void condition met | "{E} ({short}) is void under its registered rule ({void_rule}); no value is reported." |
| C-NE | not_estimable | "{E} ({short}) was not estimable ({reason}). Coverage: {cov}." |
| C-NR | not_run | "{E} ({short}) was not run ({reason})." |

Verbs by label:
- O: ran, produced, matched, failed, refused.
- PT: passes, rejects by construction, enforces.
- EA: was associated with, differed by.

E15 carries guard M-G. Its "no connection was made" reading needs `{g_comp}` = yes and `{g_agree}` = yes. Otherwise
the row gives the count with: "No reading of the count is given (guard check computed: {g_comp}; agrees: {g_agree})."

### 1.5 Rounding (proposed defaults; R-1 asks for a ruling, Part 7)

The scripts print 4 or 6 decimals (b27 `fmt` 4; b31 and b39 intervals 6). No paper rule exists. Proposed rules:

| Quantity | Text | Tables R1-R9 | TR 7.1 |
|---|---|---|---|
| counts, n, k/n | integer, never rounded | integer | integer |
| proportion, rate, share, recall, accuracy, AUC, rho, ICC | 3 decimals | 3 decimals | as in the result file |
| difference (HL, paired difference, Newcombe estimate, bootstrap estimand) | signed, 3 decimals | signed, 3 decimals | as in the file |
| interval ends | same decimals as their estimate | same | as in the file |
| raw p, Holm p, BH q | 3 significant digits; below 0.001 written "< 0.001" | 3 significant digits, scientific below 0.001 | as in the file |
| MDE | 3 decimals, in the registered unit (d or the metric's own unit, as the entry states) | same | as in the file |
| USD | 2 decimals | 6 decimals (wire-log `charged_usd` precision) | 6 decimals |
| wall time | seconds, 1 decimal | same | as in the file |
| slope (E46), effective number (E44) | 3 decimals | 3 decimals | as in the file |

How to round:
- Round once, from the full-precision JSON value. Never round a value that was already printed rounded.
  - Rulings §36 ruling 3 traces T1's 0.208 to a double rounding.
- Use the formatter's half-even rounding in Python or C++ fixed formatting. Never round by hand.
- The threshold rule in 1.3 overrides this table.

---

## 2. Table shells (provisional numbers R1-R9; final numbers set in the post-run manuscript pass, b7; Table 11 stays last in Section 6)

**Table R1 (slot C). Run and coverage inventory.**

Entries and cells are counted apart, never in one column. FS 1.1a gives the status mapping.

| Unit | Planned | Attempted | Completed | Valid | Failed | Skipped | Not run (codes) | Unique .mid | Duplicates | Seeds | Model id | Cost (USD) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RC1 offline entries (42) | | | | | | | | | | | none | 0 |
| RP-031 stage 1 cells | | | | | | | | | | | | |
| Paid supplement stage 2 cells | | | | | | | | | | | | |
| R-1..R-6 cells (item 36) | | | | | | | | | | | | |

Identities checked before printing:
- planned = attempted + skipped;
- attempted = valid + failed.

**Table R2 (slot D).** Checks, censuses and by_construction (22 rows). Columns: entry; weight; label; quantity; value;
interval (if registered); n; rule; verdict code (1.4); guard (E15); deviations.

**Table R3 (slot E).** The 17 contrasts, in TR order. Columns:
- entry; family;
- primary (short); direction registered;
- `{est}` and `[{lo}, {hi}]`; `{n}`/`{n_reg}`;
- raw p; Holm-adjusted p (m = 17); MDE;
- E39 label; guard (E10, E59);
- verdict code (1.3); deviations.

No grade column.

**Table R4 (slot F).** E56, E57, E58. Columns: entry; label; quantity; value; interval (E56 only); n; RC1-3 tool-call
share (E56 only, or "not reported"); deviations 22, 23, 25, 26.

**Table R5 (slot G, registered paid).** RP-031 stage 1 and stage 2 per arm (A, B, C, D, R). Columns: cells; valid;
failed; uncertain; not started; adherence ITT; adherence PP; charged USD; tokens; calls.

**Table R6 (slot G, registered paid contrasts).** C vs A, C vs B, C vs D (m = 3). Columns: n pairs; zero differences;
HL; interval; W; raw p; Holm-adjusted p (m = 3); MDE; ITT and PP rows.

**Table R7 (slot G, item 36, apart).** R-1..R-6 per block. Columns: line; arm; planned; attempted; completed; valid;
failed; skipped; charged USD; rv2.sh check; C2 check. Separated from R5 and R6 by a rule line and a label row.

**Table R8 (slot H).** Not run or not estimable. Columns: entry or part; status; reason code; declared before the runs
(yes/no, with source); source confirming it (run list or result file); p = 1 in Holm (primaries only).

**Table R9 (post-RC1, Part 6; outside Section 6.2).** One sub-table per line (R9a T1 re-report, R9b T1b, R9c T2, R9d
RR-1, R9e RR arm samples, R9f O and O-min, R9g O4 listening, R9h plan16k, R9i E32 lines 2-3). Each sub-table carries
its line label in its caption.

---

## 3. Slot templates

### Slot A (abstract)

**Sentence:** "Of the {planned_e} registered RC1 entries, {att_e} were attempted, {comp_e} completed, {valid_e} were
valid and {fail_e} failed; {nr_e} were not run ({codes}). The paid lines attempted {att_c} of {planned_c} cells, of
which {valid_c} were valid."

**Fields:** Table R1 rows. The cell figures sum RP-031 stage 1, stage 2 and R-1..R-6. The R-1..R-6 cells are also
named apart: "({ux_c} of them in the unregistered item-36 supplement)".

**Branches:**
- If `{nr_e}` = 0, drop the bracket.
- If the paid lines sent no cell, write "The paid lines sent no request."

### Slot B (Section 4.2)

**Sentence:** "The RC1 runs used candidate {sha} (freeze record {fr}, bin-root manifest {bm}), built with {toolchain}.
The offline entries ran from {t0} to {t1} EST, and the paid lines from {p0} to {p1} EST, on {host} ({os}, {cpu}). {k}
runs failed the environment check and are recorded as not run (environment mismatch)."

**Fields:** FR, OL and CU (CW 2.1); FS 6.6. Times are in EST.

**Branches:**
- If `{k}` = 0, write "No run failed the environment check."
- Any per-run environment difference goes to TR 7.1, one line per run.

### Section 1 post-run line (arm C against arm D)

**Fields:** stage 2 C vs D, from `studio stats paired`/`adjust` (PS). n is the number of pairs. Cost is the charged
USD median per brief for arm C and for arm D.

**Sentence by branch** (label L-PS):

| Branch | Sentence |
|---|---|
| V-DH(m=3) | "Arm C's brief adherence was higher than arm D's in this exploratory run: HL {hl} [{lo}, {hi}], n = {n} briefs; raw p {p} (exploratory, unadjusted); Holm-adjusted p {p3} (m = 3, exploratory); median cost per brief C {usd_c}, D {usd_d} USD." |
| V-DR(m=3) | "Arm C's brief adherence was higher than arm D's at raw p {p} (exploratory, unadjusted), but not after Holm (Holm-adjusted p {p3}, m = 3, exploratory): HL {hl} [{lo}, {hi}], n = {n}; median cost per brief C {usd_c}, D {usd_d} USD." |
| V-ND | "Arm C's and arm D's brief adherence were not distinguished at the stated MDE ({mde}): HL {hl} [{lo}, {hi}], n = {n}; raw p {p}; Holm-adjusted p {p3} (m = 3, exploratory); median cost per brief C {usd_c}, D {usd_d} USD." |
| V-OP | "Arm D's brief adherence was higher than arm C's in this exploratory run: HL {hl} [{lo}, {hi}], n = {n}; raw p {p}; Holm-adjusted p {p3} (m = 3, exploratory); median cost per brief C {usd_c}, D {usd_d} USD." |
| V-NE | "The arm C against arm D contrast was not estimable ({reason})." |

The "matched budget" wording follows CW 4.4 items 1-3: "designed to match", never "matched", unless `{usd_d}` against
`{usd_c}` is printed beside it.

### Slot C

Table R1, with one lead sentence: "Table R1 lists planned, attempted, completed, valid, failed, skipped and not-run
units per entry and per paid line; entries and cells are counted apart."

### Slot D

Table R2. One sentence per row from 1.4, with the entry parameters in Part 4.2. These rows move no claim; write
"These rows move no claim" once.

### Slot E

Table R3. One sentence per row from 1.3, with the entry parameters in Part 4.1.

Fixed lead: "Each row is an exploratory association unless marked; raw p values are exploratory and unadjusted, and
Holm-adjusted p values use m = 17 with not-run and not-estimable members at p = 1."

### Slot F

Table R4, with Part 4.3.

### Slot G

Tables R5-R7, with Part 5.

### Slot H

Table R8. One sentence per row: "{entry or part} was not run ({code})" or "was not estimable ({reason}). {Declared
before the runs ({source}) | Not declared before the runs.} The status is taken from {run list | result file}."

E31's parts follow b38 §2.1: each is reported as "no source", never as zero, null or "no effect" (rulings §46).

### Slot I (Section 7.2)

Write it only after C-H are filled. Steps and entries follow CW 4.5.

**Sentence per step:** "{Step}: RC1 adds {k_ran} of {k_step} entries ({list}). Of its {k_c} contrast rows, {n_dh}
held in the registered direction after Holm (m = 17, exploratory), {n_dr} only at raw p, {n_nd} were not
distinguished at the stated MDE, {n_op} lay opposite, and {n_ne} were not estimable or not run; its {k_chk} check rows
held in {n_pass} and did not hold in {n_fail} (Tables R2-R4)."

**Branches:**
- Drop a zero clause.
- With no contrast on the step, drop the contrast clause.

**Re-execution sentence:** "Of the planned reproduction steps (W, Linux Track A, macOS A-ind), {ran_list} ran and
{notrun_list} did not; {for each step that ran: its counts by TAC label from FS 6.7}." A step that has not run gets
no result words.

### Slot J (Section 8.2 item 19)

As b46 §1 proposes:
- Item 19 becomes "**RC1 and the later exploratory lines:** see Section 8.3".
- Section 8.3 takes b46 §2.
- b46 items marked [after T6] are filled from Table R8, FS "+ new" fields and the O4 session record.
- Fill sentence for each new item: "{n}. **{title}.** {one-sentence fact from the record} ({source})."

### Table 11 "new" rows

**Row:** "| {item} | {summary from deviations.md item text} | {entry or slot} |"

- One row per deviations.md item added during or after RC1.
- b38 §2.1 lists three E31 rows that wait for item numbers.

---

## 4. Per-entry parameters (42 registered entries)

The FS sheet template stays the base text. The parameters below plug into 1.3 or 1.4. `{short}` is the FS primary
name. Each row also carries `{dev}` and the FS disclosure sentence.

### 4.1 Contrasts (slot E, Table R3, label L-CF, 17 rows)

| E | Family | `{dir}` (registered direction) | `{opp}` | `{ref}` for V-ND | Allowed branches | Notes |
|---|---|---|---|---|---|---|
| E02 | C02-R1 | "notes-only form adherence was higher with the full plan than with the flat-SECTION ablation" | "lower with the full plan" | the flat ablation | DH DR ND OP NE NR, M-FB | n = briefs (24) |
| E03 | C16-R1 | "median per-song rho exceeded 0.9 on all five parameters" | "at or below 0.9 on at least one parameter" | 0.9 | DH DR ND OP NE NR, M-FB | `{est}` is written as five values ({r1}..{r5}); `{p}` is the largest of five; no single interval |
| E04 | C15-R2 | "mean per-song motif-finder recall exceeded 0.8" | "below 0.8" | 0.8 | DH DR ND OP NE NR, M-FB | add "over 672 positives: {recall_672}" (FS) |
| E05 | C05-R2 | "the false-pass rate on invalid items was below 0.05" | "above 0.05" | 0.05 | DH DR ND OP NE NR, M-FB | Wilson interval; n = 600 items |
| E06 | C07-R3 | "the adjacent false-refusal rate was below 0.10" | "above 0.10" | 0.10 | DH DR ND OP NE NR, M-FB | quiet window (rulings §37). A window failure gives NR with the failure reason (§37) |
| E08 | C09-R1 | two parts: (a) loss count, label O: "{k} accepted revisions were lost in {n} kills"; (b) "the loss rate was below 0.01" (EA, exact binomial) | (b) "above 0.01" | 0.01 | DH DR NT ND OP NE NR | V-NT when (b) has p < 0.05 and loss_count > 0 (cond2 = "loss count 0"). The (a) sentence is always printed first (TR 7.2 "two parts") |
| E10 | C13-R3 | "the unguarded campaign's exploit share exceeded the random-search share" | "was below the random-search share" | the random-search share | DH DR ND OP NE NR, M-FB, **M-G** | add "{nz} non-zero differences of 24" |
| E17 | C17-R3 | "the cadence-at-boundary rate was higher with the boundary-aware seam than with the current one" | "lower with the boundary-aware seam" | the current seam | DH DR ND OP NE NR, M-FB | |
| E29 | C06-R1 | "the anytime AUC was higher for the loop (L) than for one-shot best-of-N (O)" | "higher for O" | O | DH DR ND OP NE NR, M-FB | if non-zero pairs < 5, use V-NE with reason "not testable on this fixture set (V2:23)"; also k and ties by construction. Quiet window (§37) |
| E31 | C18-R2 | "the held-out motif link rate over chance was higher in A than in B" | "lower in A" | B | NE NR (declared); DH..OP only if the result file holds an estimate (FS label line) | b38 §2.1 wording for E31 secondaries and slot H; no-source cells never 0 (§46) |
| E32 | C18-R4 | "mean per-song guard recall on planted near-duplicates exceeded 0.8 with the false-flag upper bound at or below 0.1" | "below 0.8" | 0.8 | DH DR NT ND OP NE NR, M-FB | V-NT when cond2 "false-flag upper <= 0.1" fails. Part 2 always goes to slot H (item 29). Frozen-line status comes from the result file; the re-analysis on a corrected writer is Part 6.9, never this row |
| E43 | C13-R1 | n/a | n/a | n/a | NR (declared, `holdout_sealed`), confirmed from the run list | TR wording O-6 |
| E47 | C04-R3 | "per-song fault recall at threshold 0.15 exceeded the random-locator expectation" | "was below it" | the random-locator baseline | DH DR ND OP NE NR, M-FB | 24 song differences |
| E50 | C05-R3 | "one-turn repair success was higher in arm C than in arm B (code-level means)" | "lower in arm C" | arm B | DH DR ND OP NE NR, M-FB | if reachable codes < 25, use V-NE with that reason (registered) |
| E52 | C01-R4 | "notes-only exact key accuracy on clear 8-bar passages exceeded 0.90" | "below 0.90" | 0.90 | DH DR ND OP NE NR, M-FB | if the result is not_run: method_not_validated, the row follows rulings §38: V-NR with the reason and the cluster count only, no estimate, plus a disclosure line |
| E59 | C13-R1 | "the composite separated the fixture songs from every trivial generator with AUC above 0.75" | "AUC at or below 0.75 against at least one generator" | 0.75 | DH DR ND OP NE NR, M-FB, **M-G** | `{est}` is written as three AUCs; `{p}` is the largest of three. Family C13-R1 has m = 2 (TR 7.2 only) |
| E63 | C01-R3 | n/a | n/a | n/a | NR (declared, `holdout_sealed`), confirmed from the run list | TR wording O-6 |

E39 robustness label (`{e39}`) is printed in Table R3 as a column with no sentence. Its effect is in TR 7.2 only
(M-2).

### 4.2 Checks, censuses, by_construction (slot D, Table R2, 22 rows)

Rules are the registry `support_rule` texts, quoted in the row.

| E | Weight | Label | `{qty}` / `{unit}` | Rule (verbatim key) | Branches | Notes |
|---|---|---|---|---|---|---|
| E01 | check | O | SMF identity rate release vs core-release; repeat identity / items | identity_rate(arm1, arm2) == 1.0 and repeat == 1.0 | PASS FAIL NE NR | /fp arm reported beside (V2:48) |
| E07 | check | O | notes round-tripped exactly; unreported differences / notes | unreported_differences == 0 | PASS FAIL NE NR | |
| E09 | check | O | composite ICC(1) with interval / briefs | composite_icc >= 0.5 | PASS FAIL NE NR | |
| E11 | census | O; PT for the by-construction discordant count | top-candidate adherence pass rate per ranker / pools | none | DESC NE NR | |
| E13 | census | O | token-cap stop share per provider and call type / calls | none | DESC NE NR | |
| E14 | check | PT | documented terminal-state share; silent switches; automatic resends / cells | share == 1.0, 0, 0 | PASS FAIL NE NR | |
| E15 | check | O, **M-G** | endpoints owned; canary egress / probes | 0 and 0 | PASS FAIL NE NR | attempt history in TR 7.1. A quiet-window failure gives NR (§37) |
| E26 | check | O | content root hash identity; file-level identity rate / files | hashes equal and positive control detected | PASS FAIL NE NR | `{e26}` feeds TR 7.2 |
| E34 | by_construction | PT | contained planted cases in arm 1 / cases | 240 of 240 | PASS FAIL NE NR | |
| E35 | by_construction | PT | false accepts; crashes; silent drops / inputs | 0, 0, none | PASS FAIL NE NR | Wilson interval / rule of three printed |
| E36 | by_construction | PT | violations over (role, script) cases | 0 | PASS FAIL NE NR | |
| E39 | census | O | same-sign share and label per primary / specifications | robust >= 0.9; fragile < 0.5 | DESC NE NR | one line per primary covered; primaries not covered are listed |
| E41 | check | O | violations on invariant/equivariant pairs; negative control flagged / pairs | 0 and flagged | PASS FAIL NE NR | TIMEOUT cuts (3600 s) go in the shrink field; quiet window (§37) |
| E42 | check | O | explicit-field agreement, cluster CI / paraphrases | lower >= 0.90 and every field >= 0.90 | PASS FAIL NE NR | |
| E44 | census | EA | effective number of metrics with song-cluster interval | descriptive; void if the duplicated-metric control does not cluster | DESC VOID NE NR | |
| E46 | census | EA | log-log slope of wall time on note count; timings / stages | descriptive; void if a stage is missing | DESC VOID NE NR | host and build named; quiet window (§37) |
| E48 | check | O | checker recall; false-flag rate / statements | recall >= 0.9 and false-flag <= 0.02 | PASS FAIL NE NR | |
| E49 | check | O | crashes; timeouts; rejected grammar sentences; non-idempotent formats / cases | all 0 | PASS FAIL NE NR | TIMEOUT cuts in the shrink field; quiet window (§37) |
| E51 | check | O | per-rule precision and recall lower bounds / rules | each >= 0.90 | PASS FAIL NE NR | FAIL lists the rules below the bound |
| E60 | by_construction | PT | refusal rate on stale non-conflicting cases / cases | none in registry; documented property 1.0 | PASS (= 1.0) FAIL NE NR | use CW 4.4 item 10 neutral wording |
| E64 | check | O | metrics moved under the null control / metrics | 0 | PASS FAIL NE NR | |
| E65 | check | O | realisations with a silent preset fallback | 0 | PASS FAIL NE NR | |

### 4.3 Reanalyses (slot F, Table R4, 3 rows)

| E | Label | `{qty}` | Branches | Sentence (D-DESC form) |
|---|---|---|---|---|
| E56 | EA (paired difference, no test) | prompt-level adherence pass rate per arm; paired difference claude-tools minus direct, HL with bootstrap interval | DESC NE NR | "E56: the prompt-level adherence pass rate differed by {est} [{lo}, {hi}] between claude-tools and direct ({n} prompts; regenerated corpus, item 23). The share of claude-tools cells that called a tool was {share} ({k} of {m})." If that share is not computed: "The share of claude-tools cells that called a tool is not reported." |
| E57 | EA (two arms, discordant counts, no test) | realised-key satisfaction of claude-direct-mgl and P-hint at seed 2026; discordant counts | DESC NE NR | "E57: realised-key satisfaction was {a} for claude-direct-mgl and {b} for P-hint ({n} prompts; discordant {d1} and {d2})." |
| E58 | O | count of unexplained recompile mismatches by cause (a)-(d) | DESC NE NR | "E58: {k} accepted plans realised differently on the evidence build without a listed cause; by cause: {a}, {b}, {c}, {d} ({n} plans)." |

---

## 5. Slot G: registered paid lines and the item-36 supplement (RC1, exploratory)

### 5.1 RP-031 stage 1

- **Label:** L-PD.
- **Table:** R5.
- **Fields:** RPT T1-T3; FS §4.

| Branch | Sentence |
|---|---|
| ran | "RP-031 stage 1 ran {n} of 6 briefs on all three arms ({pl} partial, listed). Brief adherence (median, range; ITT): A {a}, B {b}, C {c}; R reference {r}. Cost per cell {cost} USD. No test was registered." |
| part not run | as above, plus "{k} cells were not started ({reason})." |
| not run | "RP-031 stage 1 was not run ({reason})." |

Arm-to-arm sentences use EA verbs only ("was higher in this sample"). Arm R is written "0 (offline, by construction)"
in cost cells (CW 4.4 item 9).

### 5.2 Paid supplement stage 2 (C vs A, C vs B, C vs D)

- **Label:** L-PS.
- **Tables:** R5 and R6.
- **Fields:** PS (`studio stats paired`, `adjust`); RPT T4.

Each of the three contrasts takes the 1.3 branches with m = 3 in place of 17. `{dir}` is "brief adherence was higher
in arm C than in arm {X}". Then:

- "Arm B called a tool in {share} of its cells ({k} of {m}); tools offered is not tools used."
- ITT is the main row; PP is a sensitivity row in R6 with no sentence.

### 5.3 R-1..R-6 (item 36)

- **Label:** L-UX.
- **Table:** R7.
- **Sentence per block:** "{line} ({arm}, {settings}): {status}; {valid} of {planned} cells valid, {failed} failed, {skipped} not started; charged {usd} USD."
- **Block statuses:** complete / cut ({reason}) / not run ({reason}).
- No estimate pools R-blocks with R5 or R6 cells.
- R-1 arm B's per-protocol row is written "not estimable (rulings §20.7)" when the block's records confirm the §20.7
  condition.

---

## 6. Post-RC1 lines (separate subsection; label L-P; never in Section 6.2 tables or counts)

Proposed place: a new subsection "6.4 Later exploratory lines (not RC1)" after Table 11, or the technical report.
Placement is item U-6.

Fixed lead: "These lines ran after or beside RC1, on other builds or settings. They are exploratory, are not RC1
evidence, and are never pooled with RC1 rows or with each other except where a protocol registers a pooled
descriptive row."

### 6.1 T1 re-report (MIDI lane, frozen build)

- **Table:** R9a.
- **Fields:** b31 `rr1` JSON `t1.table`, `t1.m10` {estimate, lower, upper, phi}, `t1.m8`.
- **Sentence:** "T1 is re-reported with Newcombe method 10 (rulings §36 ruling 3): {est} ({lo}, {hi}), 90%; method 8, as first printed: ({lo8}, {hi8})."
- The verdict words are those of t1-report.md, restated only if §36 ruling 3 still holds them (§36 says they hold).
  No new verdict.

### 6.2 T1b (b31 `paired_analysis.py t1b`)

- **Table:** R9b (shells T1b-T1..T6 of b4 Part 1).
- **Label:** "MIDI lane exploratory, frozen build; not RC1".
- **Fields:** `verdict`, `verdict_extra[]`, `medium.primary` [e,f,g,h], `medium.primary_m10`, `medium.primary_m8`,
  `medium.sensitivity_m10`, `high.primary_m10`, `rules.a.{loop_limit_12, run_12, threshold, holds}`,
  `rules.b.{estimate, lower, holds}`, `rules.c.{ratio, holds, note}`, `lines_not_run`, `high_estimate_below_0`.

| `verdict` | Sentence |
|---|---|
| "12 supports a default change" | "T1b: at medium effort, rules (a)-(c) held: {ll12} of {run12} @12 cells hit the loop limit (threshold {thr}); acceptance @12 minus @6 {est} ({lo}, {hi}), 90% method 10, n = {n} pairs; USD per accepted plan ratio {ratio}. By its protocol, 12 supports a default change." |
| "12 still binding" | "T1b: rule (a) failed: {ll12} of {run12} @12 cells hit the loop limit (threshold {thr}). By its protocol, 12 is still binding. Acceptance @12 minus @6 {est} ({lo}, {hi}), n = {n}." |
| "no gain per USD shown at 12" | "T1b: rule (a) held; rule {b and/or c} failed (estimate {est}, lower {lo}; cost ratio {ratio}). By its protocol, no gain per USD is shown at 12." |
| "not estimable at 12" | "T1b is not estimable at 12: no @12 medium cell reached the model ({extra})." |
| "not estimable at 12: billed USD not given" | "T1b is not estimable at 12: billed USD was not given for {lines}. The cells.jsonl cost ratio, not G5, is {sens_ratio}." |

Each `verdict_extra` item is appended verbatim:
- "not supported at high effort; the default stays 6";
- "12 not cost-effective; 9 untested";
- "(c) ...".

Then append: "Method 8 (sensitivity): ({lo8}, {hi8}). Lines not run: {lines_not_run}."

"By its protocol" is fixed wording. The verdict is the protocol's decision label, not a claim.

### 6.3 T2 (b27 `t2_analysis.py`; run-log facts from b41)

- **Table:** R9c (shells T2-T1..T5 of b4 Part 2).
- **Label:** b27 `LABEL`: "MIDI lane exploratory study T2 on unfrozen build 8555d5e46; not evidence".
- **Fields:** `n_complete`, `n_tokens_blocks`, `incomplete_blocks`, `estimates.{tokens, turns_h, turns_approved}`,
  `intervals_90.{...}`, `rules.{mean_f_1500, tokens_lower_bound, completed_1500_vs_400, usd_1500_vs_400,
  turns_h_excludes_0, turns_approved_excludes_0}`, `tokens_positive`, `turns_positive`, `k_star`,
  `sensitivity_tokens_without_reduced_caps`.

Sentence parts:

| Part | Branch | Sentence |
|---|---|---|
| tokens | `tokens_positive` true | "T2: over {n} complete blocks the tokens rule held: role-loop failure rate 400 minus 1500 {est} ({lo}, {hi}), 90% block bootstrap; mean f at 1500 {f1500}; completed songs 1500 {c15} vs 400 {c4} (tolerance {tol}); USD per song 1500 {u15} vs 400 {u4}." |
| tokens | false, with `n_complete` > 0 | "T2: the tokens rule did not hold ({failed rule names}): 400 minus 1500 {est} ({lo}, {hi}); mean f at 1500 {f1500}; completed {c15} vs {c4} (tolerance {tol}); USD {u15} vs {u4}." |
| tokens | `n_complete` = 0 | "T2: no complete block; nothing is estimable, and k* = 4 by rule." |
| turns | `turns_positive` true | "Both turns intervals excluded 0 in the favourable direction (loop-limit hits 4 minus 8 {h} ({hlo}, {hhi}); approvals 8 minus 4 {a} ({alo}, {ahi})); k* = 8." |
| turns | false | "The turns rule did not hold (loop-limit hits 4 minus 8 {h} ({hlo}, {hhi}); approvals 8 minus 4 {a} ({alo}, {ahi})); k* = 4." |
| always | | "Without reduced caps (sensitivity) the tokens estimate is {sens}. Incomplete blocks: {list}." |

Bounds of [0, 0] are written as computed. They do not exclude 0 (T2-6).

The key and preceding-batch columns come from b41 and the lead's facts. They are written "unknown" where those facts
are missing (§50).

### 6.4 RR-1 (b31 `paired_analysis.py rr1`)

- **Table:** R9d (RR-T1..T3).
- **Fields:** `verdict`, `pairs.primary` [e,f,g,h], `pairs.primary_m10`, `pairs.primary_m8`, `pooled.table`,
  `pooled.m10`, `per_arm.*.usd_per_accepted`, `t1_rules_descriptive`.

| `verdict` | Sentence |
|---|---|
| "T1 replicated" | "RR-1: tools minus direct acceptance {est} ({lo}, {hi}), 90% method 10, n = {n} pairs; the lower bound is above 0, so by its protocol T1 replicated." |
| "not replicated", interval exists | "RR-1: tools minus direct acceptance {est} ({lo}, {hi}), 90% method 10, n = {n} pairs; the lower bound is not above 0, so by its protocol T1 did not replicate." |
| "not replicated", no interval | "RR-1 has no estimable pairs ({missing} missing); by its protocol this counts as not replicated." |

Always append: "Pooled T1 + RR-1 (descriptive, no verdict): {pest} ({plo}, {phi}), n = {pn}. Method 8: ({lo8}, {hi8})."

If RR-1 is cut by its cap: "RR-1 was cut ({reason}); {n} complete pairs analysed" (RR-c).

### 6.5 RR-2..RR-5 arm samples

- **Table:** R9e (RR-T4..T6).
- **Label:** "sensitivity rows beside RC1's own; no test, no p, not in any Holm family".
- **Sentence:** "With the RR samples, the per-brief range and SD of arm {X} were {r} and {s} (RC1 only: {r0}, {s0})."
- No script exists yet; item U-4.
- This analysis waits until T6 (b4 RR check 5).

### 6.6 Protocol O: F vs O and O vs O-min (b39 `o_analysis.py`)

- **Table:** R9f (O-T1..T7).
- **Labels:**
  - F vs O: `LABEL_O`;
  - O vs O-min: `LABEL_OMIN`, "exploratory tools-off pilot on development briefs; not RC1, not confirmatory" (§42).
- The two contrasts are never pooled or tested three ways.
- **Fields:** `f_vs_o.primary.{cells_efgh, n, method10_90.{estimate, lower, upper, phi}, method8_90}`,
  `f_vs_o.sens_without_transport_pairs`, `f_vs_o.sens_g4_as_not_complete`, `f_vs_o.missing_pairs`, `o_vs_omin.*`
  (same keys), `per_arm[]`, `order_position`, `f_failures_completed_by_o`, `metric_profile.metrics_looked_at`.

The protocol registers no decision rule. Sentences branch only on where the interval lies.

| Branch | Sentence (F vs O; O vs O-min uses the same form with its label) |
|---|---|
| lower > 0 | "O completed more pairs than F in this sample: O minus F {est} ({lo}, {hi}), 90% method 10, n = {n} pairs (e, f, g, h = {efgh})." |
| upper < 0 | "F completed more pairs than O in this sample: O minus F {est} ({lo}, {hi}), 90% method 10, n = {n} pairs ({efgh})." |
| interval spans 0 | "O and F completion were not distinguished in this sample: O minus F {est} ({lo}, {hi}), 90% method 10, n = {n} pairs ({efgh})." |
| n = 0 | "No pair had both cells analysable; the contrast is not estimable ({missing reasons})." |

Always append:
- "Sensitivity: without transport-failure pairs {s1}; with in-song cap or key refusals as not complete {s2}; method 8 {m8}."
- "{k} pairs were missing ({reasons})."
- For O3: "{m} metrics were looked at (metric profile)."

Per-arm guard figures (form within brief, validator pass, USD, wall time) are counts only. No guard picks a winner
and no metric is called quality.

### 6.7 O4 owner listening

- **Table:** R9g (O-T8).
- **Label:** "one owner, blind, counts only, no test, never pooled".
- **Sentence:** "In {p} played pairs, O was preferred in {o}, F in {f}, and neither in {none}; part B rated {u} usable, {w} weak and {g} garbage per lane."
- If not held: "The owner listening session was not held ({reason})." This also feeds b46 items 10-11.

### 6.8 plan16k (M6a, M6b)

- **Table:** R9h.
- **Label:** "MIDI lane exploratory, frozen build, plan limit 16000; never pooled".
- **Sentence:** "plan16k: {n_ok} of {n} songs completed at plan limit 16000; plan-token stops {k}; longest completed plan {tok} tokens; charged {usd} USD."
- If not run: "plan16k did not run ({reason})."
- No protocol or script was read here; item U-5.

### 6.9 E32 lines 2 and 3

- **Table:** R9i.
- **Line 2 label:** "re-analysis on a corrected writer (deviation item 46); not a frozen-build result".
  - Sentence: "On the corrected writer, E32's registered analysis gave {est} [{lo}, {hi}], raw p {p} (exploratory, unadjusted), n = {n}; this is not the frozen-build result, which was {frozen status}."
- **Line 3 label:** "exploratory rerun after MG-1111", if it runs.
  - Sentence form as line 2 with its own label.
  - If it did not run: "The E32 exploratory rerun did not run ({reason})."
- Neither line enters the m = 17 Holm set.

### 6.10 MIDI production lane (M0-M5)

- **Label:** "MIDI production, not a study".
- Reported only as counts in R9h's companion row: songs attempted, committed, indexed .mid, plan-token stops and
  charged USD.
- No contrast is computed.

---

## 7. Unclear items (need a research ruling before the fill)

- **U-1. Which Holm value the main text uses.**
  - The manuscript (slot E), TR §7.2 and FS 1.6/1.7 write "Holm-adjusted p (m = 17)".
  - The registry and DR O-1/O-2 use per-family Holm from the R6-242 family table: m = 1 for 15 families, m = 2 for
    C13-R1. For those 15 single-member families, the family value equals the raw p.
  - FS 1.7 step 4 says the m = 17 values "must be equal" to the family table. They will not be, except by chance.
  - This skeleton uses `{p17}` in the main text and `{pfam}` in TR 7.2 only. FS 1.7 step 4 needs a correction:
    compare `{p17}` with an independent m = 17 recompute, not with the family table.
- **U-2. Branch V-NT.**
  - The runner's category when the test passes but a second registered condition fails is not documented: E08 loss
    count > 0; E32 false-flag upper > 0.1.
  - The skeleton assumes `null`. If the runner writes `contrary` or another value, the V-NT trigger must be re-keyed.
  - Also unclear: E03 and E59 with some, but not all, parameters or generators above threshold. The skeleton takes
    the branch from `{outcome}` and prints all values.
- **U-3. Rounding.** 1.5 is a proposal; no paper rule exists. Ruling R-1 is needed: decimals, "< 0.001", USD
  precision and half-even.
- **U-4. RR-2..RR-5 arm-sample analysis** has no script and no table shell beyond b4 RR-T4..T6. Its verdict set is
  descriptive only, but the variance statistic's exact computation is not fixed in a script.
- **U-5. plan16k (M6a, M6b)** has no analysis spec among the files read. Its sentence (6.8) is a placeholder form. Its
  verdict set is unclear.
- **U-6. Where the post-RC1 lines go:** a manuscript 6.4 or the technical report. b46 places their limitations in 8.3,
  but no ruling places their results.
- **U-7. O and O-min have no decision rule.** The three interval branches in 6.6 are wording choices made here. If
  research prefers estimate-and-interval only with no direction sentence, drop the first word group of each branch.
- **U-8. E31.** FS's label allows DH..OP "if the result file holds an estimate". With no link command on the frozen
  build, b38 and §42 make that branch unreachable. Keep it only as a guard against a mislabelled file.
- **U-9. E60.** The registry gives `support_rule: none` but a documented property of 1.0. Treating "= 1.0" as PASS is
  this file's reading.
- **U-10. Slot A "valid" for paid cells** depends on the C2 check per cell (FS 1.1a). Whether R-1..R-6 cells enter the
  abstract total or are named apart is a choice. The skeleton does both: they are in the total and named apart.

---

## 8. Counts

- **Slots covered:** 13.
  - A, B, C, D, E, F, G, H, I and J.
  - The Section 1 arm C vs D line, Table 11 "new" rows, and TR 7.2. TR 7.2 is a pointer only; DR fills it.
- **Table shells:** 9 (R1-R9). R9 has 9 sub-tables.
- **Entries:** 42.
  - 17 contrasts, all using the 7 V-codes of 1.3, with 2 modifiers.
  - 22 check, census or by_construction rows, using the 6 C/D codes of 1.4.
  - 3 reanalyses.
- **Sentence templates:** 92 in total.
  - 7 contrast frames and 2 modifier sentences (1.3).
  - 6 check/census frames and 1 guard sentence (1.4).
  - 8 slot sentences (A, B, C, H, I step, I re-execution, J, Table 11 row).
  - 5 arm C vs D sentences.
  - 3 RP-031, 2 stage 2 add-ons and 1 R-block sentence.
  - 3 E56-E58 sentences.
  - Post-RC1: T1 1; T1b 5 verdicts plus 1 append; T2 6; RR-1 3 plus 1 append; RR samples 1; O 4 plus 1 append; O4 2;
    plan16k 2; E32 lines 3; MIDI production 1.
- **Unclear items:** 10 (U-1..U-10).
- **Entries whose verdict set is unclear:**
  - E08 and E32 (V-NT category, U-2);
  - E03 and E59 (partial threshold, U-2);
  - E31 (estimate branch unreachable, U-8);
  - E60 (no registry rule, U-9).
- **Post-RC1 lines whose verdict set is unclear:**
  - RR-2..RR-5 (U-4);
  - plan16k (U-5);
  - O and O-min (no registered rule, U-7).
