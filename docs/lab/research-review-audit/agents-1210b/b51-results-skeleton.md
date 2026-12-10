# b51: outcome-free results skeleton (RC1 slots A-J, 42 entries, paid lines, post-RC1 lines)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent or committed. No
existing file was edited. No sealed-set path was opened, listed or searched.

**Outcome-blind.** This file gives no RC1 or post-RC1 outcome. It holds no status, estimate, interval, p, count or
cost taken from a result. Every value is a `{slot}` placeholder. After §51 it reads only rulings §53 (K5 scope) and
§60 (its answers to Part 7). A T2 result recorded later (rulings §55) was not opened, and nothing here depends on it.

**Revision 2026-12-10 (rulings §60).** U-1 (family Holm in each entry sentence, m = 17 only in the round-level count
line), U-2 (second registered condition stated beside the outcome), U-4 (RR-2..RR-5 wired to agents-1210b/b45), U-5
(plan16k descriptive only), U-6 (post-RC1 results in Section 6.4, Slot K) and U-7 (fixed interval-position wording for
O and O-min) are applied below; U-3, U-8, U-9 and U-10 are accepted as written. Part 7 records each disposition.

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
- rulings-2026-12-10.md §34-§51, §53 and §60.
- agents-1210b: b4, b27 (README and script), b31 (README and script), b39 (`o_analysis.py`; there is no README), b38,
  b40, b41 (README), b44 (Section 6.4 home, Q01), b45 (README and `rr_samples.py` output keys), b46.

Also read, to keep keys consistent:
- rev11-fill-sheets.md (FS): templates, status mapping 1.1a and Holm step 1.7.
- rc1-fill-crosswalk.md (CW).
- paper/v2/decision-rules.md (DR): O-1/O-2 (family Holm, m stated) and RL-1 (round-level Holm, m = 17).
- paper/v2/placeholders.md (PH): field tokens.
- technical-report.md §7.2 (TR).

b45 now exists (rulings §59, §60 U-4); Part 6.5 uses its `lines` and `arms` output keys.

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
| `{fam}` | `scripts/experiments/multiplicity_registry.json` `entries.<E>.family` | every contrast sentence |
| `{pfam}` | `family_table.<F>.members.<E>.holm_p` (R6-242): Holm within the entry's registered family | every contrast sentence (main text) and TR 7.2 (DR O-1/O-2) |
| `{mfam}` | number of members of `families.<F>.members` in the registry (= `family_table.<F>.m`): 1 for 15 families, 2 for C13-R1 (E43, E59) | stated beside every `{pfam}` |
| `{p17}` | FS 1.7 output: `studio stats adjust` (Holm) over the 17 primaries in TR order, not_run and not_estimable at p = 1 | round-level count line only (DR RL-1); Table R3 column labelled "m = 17, round-level count only"; TR 7.2 column; never in an entry sentence |
| `{k_rl}` | DR RL-1 count of newly backed reasons on `{p17}` (TR 7.2 worksheet) | round-level count line |
| `{cond2}`, `{cond2_val}`, `{cond2_thr}` | second registered condition, its value and threshold (Part 4.1 notes: E08, E32, E03, E59) | M-C2 clause (1.3) |
| `{e39}` | `E39.result.labels.<E>`: robust, mixed or fragile | TR 7.2 (M-2); Table R3 column |
| `{e26}` | `E26.result.differing_entries` contains E## (yes or no) | TR 7.2 (M-3) |
| `{fb}` | fallback method named in the result's deviations.md, or "none" | M-1 sentence |
| `{dev}` | deviation ids from FS plus the "+ new" field | every row |
| `{g_comp}`, `{g_agree}` | FS guard fields "guard check computed", "agrees" (E10, E15, E59) | guard sentence |

### 1.2 Labels (never pooled across labels)

| Code | Label written in the row | Applies to |
|---|---|---|
| L-CF | "registered confirmatory family {F} (Holm, m = {mfam}); reported as exploratory (owner, 2026-12-09)" | the 17 primaries |
| L-SE | "registered exploratory secondary, BH q = 0.05 within {E}:exploratory" | secondaries of the 16 entries with a family (registry governs over experiments-r6.md "Holm within the entry", rulings §46) |
| L-NF | "registered, no family: observed / product test / exploratory association" (per entry, Part 4) | checks, censuses, by_construction, reanalyses |
| L-PS | "registered paid supplement, own family m = 3; reported as exploratory" | stage 2 C vs A, B, D |
| L-PD | "RP-031, exploratory, descriptive, no test by protocol" | RP-031 |
| L-UX | "RC1 exploratory supplement (item 36), not registered, never pooled into a registered estimate" | R-1..R-6 |
| L-P | "post-RC1, exploratory; not RC1, not evidence of record" plus the line's own label (Part 6) | T1, T1b, T2, RR, O, O-min, plan16k, E32 lines 2-3 |
| L-NR | "was not run ({code})" / "was not estimable ({reason})"; "keeps p = 1 in its family Holm (m = {mfam})" for primaries | any NE or NR row |

Rules:
- No sentence mixes rows from two labels.
- No estimate is computed over rows from two labels.
- The pooled T1 + RR-1 row is the one pooled row the protocol registers, and it stays inside L-P (Part 6.4).

### 1.3 Verdict codes for the 17 contrasts

The category is the frozen analyzer's recorded `result.outcome` (rulings §60 U-2). The branch comes from `{outcome}`
first, then, for support, from `{pfam}` (DR O-1/O-2). No judgement step.

Holm in entry sentences (rulings §60 U-1): every entry sentence gives its **family** Holm value `{pfam}` with the
family `{fam}` and its `{mfam}` from the registry (m = 1 for 15 families, where the family value equals the raw p;
m = 2 for C13-R1, members E43 and E59). The m = 17 value `{p17}` never appears in an entry sentence. It appears only in
the round-level count line below (DR RL-1) and in the labelled Table R3 and TR 7.2 columns.

| Code | Condition | Main-text sentence (Table R3 note) |
|---|---|---|
| V-DH | outcome support and `{pfam}` < 0.05 | "{E} ({short}): in this exploratory run {dir}: {est} [{lo}, {hi}], n = {n} of {n_reg}; raw p {p} (exploratory, unadjusted); this held after Holm within its registered family {fam} (Holm-adjusted p {pfam}, m = {mfam}, exploratory). MDE at the achieved n: {mde}." |
| V-DR | outcome support and `{pfam}` >= 0.05 | "{E} ({short}): {dir} at raw p {p} (exploratory, unadjusted): {est} [{lo}, {hi}], n = {n} of {n_reg}; it did not hold after Holm within its registered family {fam} (Holm-adjusted p {pfam}, m = {mfam}, exploratory). MDE at the achieved n: {mde}." |
| V-ND | outcome null and `{p}` >= 0.05 | "{E} ({short}): {metric} was not distinguished from {ref} at the stated MDE ({mde}): {est} [{lo}, {hi}], n = {n} of {n_reg}; raw p {p} (exploratory, unadjusted); Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory)." |
| V-NT | outcome null and `{p}` < 0.05 (a second registered condition failed; M-C2 built in) | "{E} ({short}): {dir} at raw p {p} (exploratory, unadjusted), but the registered condition {cond2} was not met ({cond2_val}; threshold {cond2_thr}): {est} [{lo}, {hi}], n = {n} of {n_reg}; Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory)." |
| V-OP | outcome contrary | "{E} ({short}): {metric} lay opposite to the registered direction ({opp}): {est} [{lo}, {hi}], n = {n} of {n_reg}; raw p {p} (exploratory, unadjusted); Holm-adjusted p {pfam} (family {fam}, m = {mfam}, exploratory)." |
| V-NE | outcome not_estimable | "{E} ({short}) was not estimable ({reason}); it keeps p = 1 in its family Holm ({fam}, m = {mfam}). Coverage: {cov}." |
| V-NR | outcome not_run | "{E} ({short}) was not run ({reason}); it keeps p = 1 in its family Holm ({fam}, m = {mfam})." |

**Round-level count line (DR RL-1; the only main-text place for m = 17; Slot I, last sentence, and TR 7.2):**

| Branch | Sentence |
|---|---|
| `{k_rl}` >= 6 | "Round-level count: with Holm across all 17 registered primaries (m = 17, exploratory; not-run and not-estimable members at p = 1), {k_rl} reasons were newly backed, so the frozen round-level threshold (at least 6) was met in this exploratory run." |
| `{k_rl}` < 6 | "Round-level count: with Holm across all 17 registered primaries (m = 17, exploratory; not-run and not-estimable members at p = 1), {k_rl} reasons were newly backed; the frozen round-level threshold (at least 6) was not met." |

The count never changes a reason grade (RL-1).

Modifiers, appended in this order:
- **M-C2 (second registered condition, rulings §60 U-2):** for E08 (loss count 0), E32 (false-flag upper bound at or
  below 0.1), E03 (every one of the five parameters above 0.9) and E59 (every one of the three AUCs above 0.75). When
  the condition fails, it is stated in the same sentence as the outcome, right after the estimate clause: "; the
  registered condition {cond2} was not met ({cond2_val}; threshold {cond2_thr})". For E03 and E59 `{cond2_val}` lists
  every parameter or generator value and names those at or below the threshold. The branch stays the one `{outcome}`
  gives; the clause never changes the category. V-NT already carries it and does not repeat it.
- **M-FB (fallback used):** "The runner refused the registered first method; the pre-named fallback {fb} was used (deviation {dev})."
  - If `{fb}` is `descriptive`, delete the p clauses and write instead: "has no p (descriptive fallback) and keeps p = 1 in its family Holm ({fam}, m = {mfam})".
- **M-G (guard; E10, E59):** if `{g_comp}` is no, or `{g_agree}` is no:
  - replace `{dir}` or `{opp}` by "{metric}: {est} [{lo}, {hi}]";
  - append "No direction reading is given (guard check computed: {g_comp}; agrees: {g_agree})."
  - V-ND keeps its wording, because it reads no direction.
- **Threshold rule (MS 6.1):** if `{p}`, `{pfam}`, `{p17}`, `{lo}`, `{hi}` or `{est}` rounds onto a decision threshold, write
  "(at the threshold; {value to 6 decimals})" beside it.
  - Thresholds: 0.05, 0.8, 0.9, 0.1, 0.02, 0.75, 0.5, 0, -0.15, 0.01.

Words never used in these rows (MS §9 item 18, DR O-5/O-6, FS 1.6):
- supports, confirms, proves, causes, improves;
- null, no effect, not distinguished (in NE and NR rows);
- "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory".

The registered category names go to TR 7.2 only, quoted as names.

**TR 7.2 row (not main text).** Fields: E; `{outcome}` quoted; `{p}`; `{pfam}` (family `{fam}`, m = `{mfam}`);
predicate on `{pfam}`; `{p17}` (m = 17, round-level count only); claim-table status; `{fb}`; `{e39}`; `{e26}`; DR rule
(O-1..O-6, M-1..M-4); reason state change; grade (G-1, G-2). These are filled by DR; this file adds no wording. TR 7.2
ends with the round-level count line above.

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

### 1.5 Rounding (accepted, rulings §60 U-3)

The scripts print 4 or 6 decimals (b27 `fmt` 4; b31 and b39 intervals 6). Rulings §60 U-3 accepts this table,
including "round once from full precision":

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
- raw p; Holm-adjusted p within the family (`{pfam}`, header "Holm-adjusted p (family, m stated)", with `{mfam}` in
  the cell); Holm-adjusted p (`{p17}`, header "m = 17, round-level count only (RL-1)"); MDE;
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
(yes/no, with source); source confirming it (run list or result file); p = 1 in the family Holm, with m (primaries only).

**Table R9 (post-RC1, Part 6; in Section 6.4, Slot K, never in Section 6.2 or in any RC1 table; rulings §60 U-6).**
One sub-table per line (R9a T1 re-report, R9b T1b, R9c T2, R9d
RR-1, R9e RR arm samples, R9f O and O-min, R9g O4 listening, R9h plan16k, R9i E32 lines 2-3). Each sub-table carries
its line label in its caption.

---

## 3. Slot templates

### Slot A (abstract)

**Sentence:** "Of the {planned_e} registered RC1 entries, {att_e} were attempted, {comp_e} completed, {valid_e} were
valid and {fail_e} failed; {nr_e} were not run ({codes}). The paid lines attempted {att_c} of {planned_c} cells, of
which {valid_c} were valid."

**Fields:** Table R1 rows. The cell figures sum RP-031 stage 1, stage 2 and R-1..R-6. The R-1..R-6 cells are also
named apart: "({ux_c} of them in the unregistered item-36 supplement)" (§60 U-10, accepted).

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

Fixed lead: "Each row is an exploratory association unless marked; raw p values are exploratory and unadjusted.
Each row's Holm-adjusted p is within its registered claim family, with m stated (m = 1 except family C13-R1, m = 2);
not-run and not-estimable members enter at p = 1. The m = 17 column serves only the round-level count (Section 7.2)."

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
held in the registered direction after Holm within their families (m stated per row in Table R3, exploratory), {n_dr}
only at raw p, {n_nd} were not
distinguished at the stated MDE, {n_op} lay opposite, and {n_ne} were not estimable or not run; its {k_chk} check rows
held in {n_pass} and did not hold in {n_fail} (Tables R2-R4)."

**Branches:**
- Drop a zero clause.
- With no contrast on the step, drop the contrast clause.

**Re-execution sentence:** "Of the planned reproduction steps (W, Linux Track A, macOS A-ind), {ran_list} ran and
{notrun_list} did not; {for each step that ran: its counts by TAC label from FS 6.7}." A step that has not run gets
no result words.

**Last sentence of Slot I:** the round-level count line of 1.3 (DR RL-1). It is the only main-text sentence that uses
the m = 17 value.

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
| E03 | C16-R1 | "median per-song rho exceeded 0.9 on all five parameters" | "at or below 0.9 on at least one parameter" | 0.9 | DH DR ND OP NE NR, M-FB, M-C2 | `{est}` is written as five values ({r1}..{r5}); `{p}` is the largest of five; no single interval. M-C2 when some but not all parameters exceed 0.9: cond2 = "median rho above 0.9 on every parameter" |
| E04 | C15-R2 | "mean per-song motif-finder recall exceeded 0.8" | "below 0.8" | 0.8 | DH DR ND OP NE NR, M-FB | add "over 672 positives: {recall_672}" (FS) |
| E05 | C05-R2 | "the false-pass rate on invalid items was below 0.05" | "above 0.05" | 0.05 | DH DR ND OP NE NR, M-FB | Wilson interval; n = 600 items |
| E06 | C07-R3 | "the adjacent false-refusal rate was below 0.10" | "above 0.10" | 0.10 | DH DR ND OP NE NR, M-FB | quiet window (rulings §37). A window failure gives NR with the failure reason (§37) |
| E08 | C09-R1 | two parts: (a) loss count, label O: "{k} accepted revisions were lost in {n} kills"; (b) "the loss rate was below 0.01" (EA, exact binomial) | (b) "above 0.01" | 0.01 | DH DR NT ND OP NE NR, M-C2 | Branch from the recorded `{outcome}` (§60 U-2). cond2 = "loss count 0": if loss_count > 0, V-NT when the outcome is null and (b) has p < 0.05, otherwise the M-C2 clause in the outcome's own sentence. The (a) sentence is always printed first (TR 7.2 "two parts"). Family C09-R1, m = 1 |
| E10 | C13-R3 | "the unguarded campaign's exploit share exceeded the random-search share" | "was below the random-search share" | the random-search share | DH DR ND OP NE NR, M-FB, **M-G** | add "{nz} non-zero differences of 24" |
| E17 | C17-R3 | "the cadence-at-boundary rate was higher with the boundary-aware seam than with the current one" | "lower with the boundary-aware seam" | the current seam | DH DR ND OP NE NR, M-FB | |
| E29 | C06-R1 | "the anytime AUC was higher for the loop (L) than for one-shot best-of-N (O)" | "higher for O" | O | DH DR ND OP NE NR, M-FB | if non-zero pairs < 5, use V-NE with reason "not testable on this fixture set (V2:23)"; also k and ties by construction. Quiet window (§37) |
| E31 | C18-R2 | "the held-out motif link rate over chance was higher in A than in B" | "lower in A" | B | NE NR (declared); DH..OP only if the result file holds an estimate (FS label line; kept as a guard against a mislabelled file, §60 U-8 accepted) | b38 §2.1 wording for E31 secondaries and slot H; no-source cells never 0 (§46) |
| E32 | C18-R4 | "mean per-song guard recall on planted near-duplicates exceeded 0.8 with the false-flag upper bound at or below 0.1" | "below 0.8" | 0.8 | DH DR NT ND OP NE NR, M-FB, M-C2 | cond2 = "false-flag upper bound at or below 0.1": when it fails, V-NT if the outcome is null and p < 0.05, otherwise the M-C2 clause in the outcome's own sentence (§60 U-2). Part 2 always goes to slot H (item 29). Frozen-line status comes from the result file; the re-analysis on a corrected writer is Part 6.9, never this row |
| E43 | C13-R1 | n/a | n/a | n/a | NR (declared, `holdout_sealed`), confirmed from the run list | TR wording O-6 |
| E47 | C04-R3 | "per-song fault recall at threshold 0.15 exceeded the random-locator expectation" | "was below it" | the random-locator baseline | DH DR ND OP NE NR, M-FB | 24 song differences |
| E50 | C05-R3 | "one-turn repair success was higher in arm C than in arm B (code-level means)" | "lower in arm C" | arm B | DH DR ND OP NE NR, M-FB | if reachable codes < 25, use V-NE with that reason (registered) |
| E52 | C01-R4 | "notes-only exact key accuracy on clear 8-bar passages exceeded 0.90" | "below 0.90" | 0.90 | DH DR ND OP NE NR, M-FB | if the result is not_run: method_not_validated, the row follows rulings §38: V-NR with the reason and the cluster count only, no estimate, plus a disclosure line |
| E59 | C13-R1 | "the composite separated the fixture songs from every trivial generator with AUC above 0.75" | "AUC at or below 0.75 against at least one generator" | 0.75 | DH DR ND OP NE NR, M-FB, **M-G**, M-C2 | `{est}` is written as three AUCs; `{p}` is the largest of three. Family C13-R1 has m = 2 (with E43 at p = 1); the sentence states m = 2. M-C2 when some but not all AUCs exceed 0.75: cond2 = "AUC above 0.75 against every generator" |
| E63 | C01-R3 | n/a | n/a | n/a | NR (declared, `holdout_sealed`), confirmed from the run list | TR wording O-6 |

`{mfam}` from `scripts/experiments/multiplicity_registry.json` (read-only): m = 1 for the 15 families C01-R3 (E63),
C01-R4 (E52), C02-R1 (E02), C04-R3 (E47), C05-R2 (E05), C05-R3 (E50), C06-R1 (E29), C07-R3 (E06), C09-R1 (E08),
C13-R3 (E10), C15-R2 (E04), C16-R1 (E03), C17-R3 (E17), C18-R2 (E31) and C18-R4 (E32); m = 2 for C13-R1 (E43, E59).
16 families, 17 members.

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
| E60 | by_construction | PT | refusal rate on stale non-conflicting cases / cases | none in registry; documented property 1.0 | PASS (= 1.0) FAIL NE NR | "= 1.0" passes (§60 U-9, accepted); use CW 4.4 item 10 neutral wording |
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

Each of the three contrasts takes the 1.3 branches with the paid supplement's own family in place of `{fam}` and
m = 3 in place of `{mfam}`. These contrasts are outside the 17 primaries and never enter the round-level count.
`{dir}` is "brief adherence was higher in arm C than in arm {X}". Then:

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

Place (rulings §60 U-6): manuscript Section 6.4 "Separate prospective exploratory studies (not RC1)", added by b44
Q01, Slot K (and Slot L for 6.7). Post-RC1 results never go in an RC1 table (R1-R8) or an RC1 count.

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

### 6.5 RR-2..RR-5 arm samples (agents-1210b/b45 `rr_samples.py`; rulings §59, §60 U-4)

- **Table:** R9e (RR-T4..T6).
- **Label:** "sensitivity rows beside RC1's own; no test, no p, not in any Holm family".
- **Fields** (b45 `lines` JSON and `arms` JSON; key names checked against the implemented JSON before use, 1.1):
  - RR-T4, `lines`: `samples[]` {`arm`, `nominal`, `line`, `units`, `plans_usable`, `itt_0`, `route_failures`,
    `missing_s0`, `not_run`}; `lines.<RR-n>` {`run`, `records_ran`, `expected`, `billing_reruns`, `billed_usd`,
    `booked_usd`, `cells`, `tail_alarm` (aisong lines only)}; `spend` {`billed_usd`, `cap_usd`, `within_cap`,
    `booked_not_billed_usd`}; `errors`.
  - RR-T5, `arms`: `variance[]` {`scenario`, `arm`, `measure` (itt, pp, s0), `briefs_with_2plus`, `samples_per_brief`,
    `median_range`, `median_sd`, `briefs_validity_differs`}; `undefined_briefs`; `brief_agg`.
  - RR-T6, `arms`: `contrasts[]` {`scenario`, `measure` (itt, pp), `contrast` (C - A, C - B, C - D), `n`,
    `median_diff`, `hl_shift`, `min`, `max`, `positive`, `zero`, `negative`}. The "registered cells (cross-check
    only)" scenario is never printed as an RC1 value; RC1's own values come from Slot G.
  - Scenarios: "RC1", "RC1 + RR", and, only if `rc1x` rows exist, "RC1 + RC1 extra" and "RC1 + RC1 extra + RR",
    each named by its label (b45 Q1).

Sentences (one per sub-table; ITT is the text row, PP and s0 stay in the table):

| Part | Branch | Sentence |
|---|---|---|
| RR-T4 | lines ran | "RR {line} ({arm}, {nominal}): {units} units, {plans_usable} usable plans, {itt_0} failed (ITT 0), {route_failures} route failures, {missing_s0} refused or capped (0 in the sensitivity row), {not_run} not started; {records_ran} of {expected} records ran; billed {billed_usd} USD (booked, not billed: {booked_usd})." |
| RR-T4 | line not run (`run` false) or cut | "RR {line} did not run ({reason})." / "RR {line} was cut ({reason}); later lines were not run." |
| RR-T4 | spend | "The RR lines billed {spend.billed_usd} USD against the {spend.cap_usd} USD cap." If `billed_usd` is null: "The RR billed total is not estimable: a billed figure is missing for {lines}." |
| RR-T5 | per arm | "With the RR samples, the median per-brief range and SD of arm {arm} adherence (ITT) were {median_range} and {median_sd} over {briefs_with_2plus} briefs (RC1 only: {median_range_rc1}, {median_sd_rc1}); validity differed in {briefs_validity_differs} briefs." |
| RR-T6 | per contrast | "Recomputed with all samples ({scenario}), the per-brief {contrast} difference (ITT) had median {median_diff} and Hodges-Lehmann shift {hl_shift} (range {min} to {max}; {positive} positive, {zero} zero, {negative} negative; n = {n} briefs); descriptive, no test." |

- `arms` waits until T6 (RC1's registered analysis) exists (b4 RR check 5; b45 README). RR rows never replace RC1 rows.
- b45 Q1-Q14 are the script's labelled choices (rulings §59); a sentence names the choice where it applies (for
  example "sample SD, n - 1").

### 6.6 Protocol O: F vs O and O vs O-min (b39 `o_analysis.py`)

- **Table:** R9f (O-T1..T7).
- **Labels:**
  - F vs O: `LABEL_O`;
  - O vs O-min: `LABEL_OMIN`, "exploratory tools-off pilot on development briefs; not RC1, not confirmatory" (§42).
- The two contrasts are never pooled or tested three ways.
- **Fields:** `f_vs_o.primary.{cells_efgh, n, method10_90.{estimate, lower, upper, phi}, method8_90}`,
  `f_vs_o.sens_without_transport_pairs`, `f_vs_o.sens_g4_as_not_complete`, `f_vs_o.missing_pairs`, `o_vs_omin.*`
  (same keys), `per_arm[]`, `order_position`, `f_failures_completed_by_o`, `metric_profile.metrics_looked_at`.

The protocol registers no decision rule. Sentences give the interval and its position against 0 with fixed wording
("above 0", "includes 0", "below 0"), labelled exploratory, with no verdict words (rulings §60 U-7). No sentence says
which arm "completed more", "won" or was "not distinguished".

| Branch | Sentence (F vs O; O vs O-min uses the same form, its own label and the difference as b39 `o_vs_omin` orients it) |
|---|---|
| lower > 0 | "O minus F paired completion (exploratory): {est} ({lo}, {hi}), 90% method 10, n = {n} pairs (e, f, g, h = {efgh}); the interval lies above 0." |
| upper < 0 | "O minus F paired completion (exploratory): {est} ({lo}, {hi}), 90% method 10, n = {n} pairs (e, f, g, h = {efgh}); the interval lies below 0." |
| lower <= 0 <= upper | "O minus F paired completion (exploratory): {est} ({lo}, {hi}), 90% method 10, n = {n} pairs (e, f, g, h = {efgh}); the interval includes 0." |
| n = 0 | "No pair had both cells analysable; the contrast is not estimable ({missing reasons})." |

An interval end at exactly 0 is "includes 0" (the threshold rule of 1.3 applies: "(at the threshold; {value to 6
decimals})").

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

- **Table:** R9h, descriptive only (rulings §60 U-5): a rate table (songs attempted, completed, plan-token stops, other
  stops, each with its share of attempted) and a length table (plan tokens of completed plans: median, minimum,
  maximum; songs over 8192 plan tokens). No verdict, no test, no comparison with the 8192-token songs.
- **Label:** "MIDI lane exploratory, frozen build, plan limit 16000; never pooled".
- **Sentence:** "plan16k (descriptive): {n_ok} of {n} songs completed at plan limit 16000; plan-token stops {k};
  completed-plan length median {tok_med} tokens (range {tok_min} to {tok_max}); charged {usd} USD."
- If not run: "plan16k did not run ({reason})."

### 6.9 E32 lines 2 and 3

- **Table:** R9i.
- **Line 2 label:** "re-analysis on a corrected writer (deviation item 46); not a frozen-build result".
  - Sentence: "On the corrected writer, E32's registered analysis gave {est} [{lo}, {hi}], raw p {p} (exploratory, unadjusted), n = {n}; this is not the frozen-build result, which was {frozen status}."
- **Line 3 label:** "exploratory rerun after MG-1111", if it runs.
  - Sentence form as line 2 with its own label.
  - If it did not run: "The E32 exploratory rerun did not run ({reason})."
- Neither line enters any Holm computation: not family C18-R4 and not the m = 17 round-level set.

### 6.10 MIDI production lane (M0-M5)

- **Label:** "MIDI production, not a study".
- Reported only as counts in R9h's companion row: songs attempted, committed, indexed .mid, plan-token stops and
  charged USD.
- No contrast is computed.

---

## 7. Unclear items and their rulings (rulings 2026-12-10 §60; all ten closed)

The original question is kept in one line; the disposition says what this file now does.

| Item | Question (as first asked) | Ruling (§60) | Applied in |
|---|---|---|---|
| U-1 | Which Holm value the main text uses: m = 17 (MS slot E, TR 7.2, FS 1.6/1.7) or the R6-242 family value (registry, DR O-1/O-2); FS 1.7 step 4 says the two "must be equal" | Both are registered and serve different purposes. Each entry sentence uses its **family** value with m stated (m = 1 for 15 families, m = 2 for C13-R1); the round-level count (RL-1) uses m = 17. Both columns are reported, each labelled with its m; the main text gives m = 17 only in the round-level count line. FS 1.7's "must equal" is wrong and replaced by the ruling. Manuscript and TR text that applies m = 17 to single entries goes into b44 as corrections | 1.1 (`{fam}`, `{pfam}`, `{mfam}`, `{p17}`, `{k_rl}`), 1.2 L-CF and L-NR, 1.3 (all seven V-codes, M-FB, threshold rule, round-level count line, TR 7.2 row), Table R3, Slot E lead, Slot I, 4.1 (m list, E08, E59), 5.2, 6.9; b44 Q67-Q73 |
| U-2 | Category for V-NT (test passes, second registered condition fails: E08 loss count, E32 false-flag bound) and for E03/E59 partial thresholds | The frozen analyzer's recorded `result.outcome` is the category. A failing second condition is stated beside the outcome in the same sentence and never changes the category silently | 1.3 (branch source, M-C2 modifier, V-NT), 4.1 (E03, E08, E32, E59) |
| U-3 | Rounding table 1.5 | Accepted, including "round once from full precision" | 1.5 heading |
| U-4 | RR-2..RR-5 had no script | b45 exists | 6.5 (RR-T4..T6 wired to b45 `lines` and `arms` keys) |
| U-5 | plan16k verdict set | Descriptive only (rate and length tables); no verdict | 6.8 |
| U-6 | Where post-RC1 results go | Their own section (b44's 6.4), never RC1 tables | Table R9 caption, Part 6 lead |
| U-7 | O and O-min have no decision rule | Interval and its position against 0 with fixed wording ("above 0", "includes 0", "below 0"), labelled exploratory; no verdict words | 6.6 |
| U-8 | E31 DH..OP branch unreachable | Accepted (kept only as a guard against a mislabelled file) | 4.1 E31 |
| U-9 | E60 "= 1.0" passes | Accepted | 4.2 E60 |
| U-10 | R-1..R-6 cells in the slot A total and named apart | Accepted | Slot A |

Not changed by this file (outside its edit scope): `rev11-fill-sheets.md` (docs/lab/research-review-audit, not
docs/lab/paper) keeps "(m = 17, exploratory)" in its per-entry templates and step 1.7 step 4 "must be equal". Under
§60 U-1 those per-entry templates read the family value with its m, and step 1.7 serves the round-level count only,
checked against an independent m = 17 recompute. That file needs its own correction by the research lead.

---

## 8. Counts

- **Slots covered:** 13.
  - A, B, C, D, E, F, G, H, I and J.
  - The Section 1 arm C vs D line, Table 11 "new" rows, and TR 7.2. TR 7.2 is a pointer only; DR fills it.
- **Table shells:** 9 (R1-R9). R9 has 9 sub-tables.
- **Entries:** 42.
  - 17 contrasts, all using the 7 V-codes of 1.3, with 3 modifiers (M-FB, M-G, M-C2); 16 Holm families (15 with
    m = 1, C13-R1 with m = 2) plus the round-level m = 17 set.
  - 22 check, census or by_construction rows, using the 6 C/D codes of 1.4.
  - 3 reanalyses.
- **Sentence templates:** 99 in total (92 before the §60 revision).
  - 7 contrast frames, 3 modifier sentences and 2 round-level count branches (1.3).
  - 6 check/census frames and 1 guard sentence (1.4).
  - 8 slot sentences (A, B, C, H, I step, I re-execution, J, Table 11 row).
  - 5 arm C vs D sentences.
  - 3 RP-031, 2 stage 2 add-ons and 1 R-block sentence.
  - 3 E56-E58 sentences.
  - Post-RC1: T1 1; T1b 5 verdicts plus 1 append; T2 6; RR-1 3 plus 1 append; RR samples 5; O 4 plus 1 append; O4 2;
    plan16k 2; E32 lines 3; MIDI production 1.
- **Unclear items:** 10 (U-1..U-10), all ruled in §60: 6 applied (U-1, U-2, U-4, U-5, U-6, U-7), 4 accepted as
  written (U-3, U-8, U-9, U-10). Open: 0.
- **Entries whose verdict set was unclear, now fixed:** E08 and E32 (U-2, M-C2 and V-NT); E03 and E59 (U-2, M-C2);
  E31 (U-8); E60 (U-9).
- **Post-RC1 lines whose verdict set was unclear, now fixed:** RR-2..RR-5 (U-4, b45 fields, descriptive); plan16k (U-5,
  descriptive); O and O-min (U-7, interval position only).
- **Related b44 patches:** 7 (Q67-Q73), pre-result, from U-1.
