# RC1 fill fixes: log of the changes made from the fill cross-walk (before any result exists)

Status: research, 2026-12-09, research/paper worktree. Input: `rc1-fill-crosswalk.md` (committed at 455aed9b3).
Edited: `docs/lab/paper/manuscript.md` (MS), `docs/lab/paper/v2/rp031-report.md` (RPT) and `rev11-fill-sheets.md`
(FS). Read only: `docs/lab/paper/v2/decision-rules.md` (DR), `docs/lab/round6/experiments-r6.md` (REG),
`docs/lab/paper/deviations.md` and `docs/lab/paper/technical-report.md` (TR).

Not edited: frozen.json, experiments-r6.md, decision-rules.md, deviations.md, deviation-log.md, rp031-protocol.md,
paid-supplement-draft.md and technical-report.md. No run folder, result file, wire log, holdout path or private run
repository was opened, listed or searched. No RC1 outcome is stated or predicted. Every slot stays empty.

## 1. Neutral rewording (cross-walk 4.4, 16 items)

| # | File | Was | Now |
|---|---|---|---|
| 1 | MS Abstract | "against one-shot plans at a matched median cost (arm D)" | "against one-shot plans designed to match arm C's median cost (arm D)" |
| 2 | MS section 1 | "The one registered matched-budget contrast of roles against one-shot plans" | "The one contrast of roles against one-shot plans registered as a matched-budget contrast" |
| 3 | MS section 9, item 5 | "Apart from the paid supplement's exploratory arm C against arm D (Section 6), those comparisons did not run at matched budget." | "Apart from the paid supplement's arm C against arm D, registered at a matched budget (Section 6), those comparisons did not run at matched budget." |
| 4 | MS slot H | "Already declared before the runs: E43 and E63 are not run (holdout sealed); E32 part 2 is not run (item 29)." | "Declared before the runs not to run: E43 and E63 (registered not_run because the holdout stays sealed, OD-R8-1) and E32 part 2 (item 29); each status is confirmed from the run list or result file." |
| 5 | MS Table 11, row 29 | "its secondaries are not estimable" | "its secondaries are declared not estimable" |
| 6 | RPT section 9, item 3 | "Arm B reached its tool-loop limit in 6 of 6 stage 1 cells ..." | Labelled "Observed (stage 1):", with its source (`rp031-stage1-commands.md`, ruling 15883d90a); "those cells count as 0" now reads "by that ruling those cells count as 0" |
| 7 | RPT section 8, row R4 | "its stage 1 failures stand as model outcomes under ITT" | "any stage 1 failures stand as model outcomes under ITT" |
| 8 | RPT section 9, item 6 | "The Claude arms may be favoured." | "Tuning on these prompts may bias adherence in either direction against untuned prompts." |
| 9 | RPT T1, row R | charged USD median "0" | "0 (design: arm R is offline and sends no request, protocol arm R "0 USD"; not a result)". It is a design fact (rp031-protocol.md arm R, "0 USD"; paid-supplement-draft.md arm R), so the cell was kept and labelled, not cleared. |
| 10 | FS E60 disclosure | "E60's refusal rate of 1.0 is a design property, not a measured rate." | "The documented design value of E60's refusal rate is 1.0; the measured rate is reported beside it." |
| 11 | FS E41 disclosure | "so its failure is a declaration error" | "so a failure of that cell would be a declaration error" |
| 12 | FS E15 disclosure | "A zero count therefore bounds only ..." | "A zero count, if seen, bounds only ..." |
| 13 | FS E31 disclosure | "E31's primary is not estimable because no command measures cross-track motif links; it keeps p = 1 ..." | "E31's primary was declared not estimable before the run, because no command measures cross-track motif links; the status is taken from the result file. A primary that is not estimable keeps p = 1 in the Holm family." |
| 14 | FS E43 and E63 disclosures | "E43 was not run (holdout sealed)." / "E63 was not run (holdout sealed) and keeps p = 1" | "E43 [E63] is registered not_run because the holdout stays sealed (OD-R8-1); the status is confirmed from the run list." E43's next sentence became conditional ("If E43 is not run, this window gives no ..."); both end "A not-run entry keeps p = 1 in the Holm family." |
| 15 | FS E26 disclosure; E39 template | "(E43 and E63 are absent)"; "E43 and E63 not run (X8)" | "entries not run, as confirmed from the run list (E43 and E63 are declared not run), are absent"; "entries not run as confirmed from the run list: {list} (E43 and E63 declared) (X8)" |
| 16 | FS E32 template and disclosure | "part 2 not run (DEV 29)"; "part 2 cannot be measured" | "part 2 {part-2 status} (declared not run, DEV 29; status from the result file)"; "part 2 was declared not run because it cannot be measured on the evidence build (deviation 29); its status is confirmed from the result file" |

## 2. Status mapping and the not-run label

- FS new section 1.1a maps the four sheet statuses (ran, not run, not estimable, excluded by timeout guard) to the
  slot counts (planned, attempted, completed, valid, failed, skipped) plus a separate not-run status count. Definitions:
  attempted = runner invoked; completed = result file written; valid = completed and the three 1.3 checks pass;
  failed = attempted and not valid; skipped = planned and not attempted. Not run splits into "refused at start or by a
  check" (attempted, failed) and "never started" (`holdout_sealed`, DEV 29 part; skipped). Two identities are checked
  before filling: planned = attempted + skipped; attempted = valid + failed. Paid cells: ok = valid; failed and
  uncertain = failed; not started = skipped; a line that sent nothing (rc 2, ruling 150c29276) is not a cell attempt.
  Units cut inside an entry that ran stay in the shrink field. Reversible research decision: the mapping follows FS 1.1
  and 1.3 and the MS 4.2 operator rule; it changes no registered rule.
- MS evidence-label table: new seventh row "Not run / not estimable", based on DR O-5 and O-6 (verbs "was not run
  (reason code)", "was not estimable (reason)", "keeps p = 1 in Holm"; never "null", "no effect", "not distinguished").
  Its example is a pre-run fact already in the report: eight arms of the analysis plan could not run (Section 10.1).
  The lead sentence now says "seven evidence labels".

## 3. Exploratory verb rules

- FS 1.5 base template and the 11 contrast templates with "raw p {p}" (E02, E04, E05, E06, E10, E17, E29, E32, E47,
  E50, E52) now read "raw p {p} (exploratory, unadjusted), Holm-adjusted p {p_holm} (m = 17, exploratory)". E03 and E59
  read "entry/primary raw p {p} (largest of five/three; exploratory, unadjusted), Holm-adjusted p {p_holm} (m = 17,
  exploratory)". E08 got the same pair (section 4). Each of these 14 sheets has a new Fill field "Holm-adjusted p
  (m = 17, exploratory; step 1.7) ___".
- FS new section 1.6: label and verb rules for slots D, E and F, the two p phrasings, the not-run wording, outcome
  categories to TR 7.2 only, and the guard rule.
- FS new section 1.7: the Holm fill step. Order of the 17 primaries; raw p from RJ (entry p for E03 and E59); p = 1 for
  not run, not estimable (DR RL-1) and descriptive fallbacks (DR M-1); run `midigenesis_ws studio stats adjust` with
  `"correction": "holm"` on the frozen WS binary; record method id and output sha256; compare with the R6-242 family
  table (FT) and stop on any mismatch.
- E44 and E46: FS "Label (slot D): exploratory association" lines (correlation-matrix summary with interval; slope of
  wall time on note count); MS slot D names both as exploratory association.
- E56 and E57: FS "Label (slot F): exploratory association ..., no test" lines; E58 "observed". MS slot F no longer says
  "Description only"; it names E56 and E57 as comparisons (exploratory association, no test) and E58 as observed.
- Guard fields: E10, E15 and E59 Fill lines gained "guard check computed (yes/no) ___; agrees (yes/no) ___", and their
  templates end "Guard check computed: {yes/no}; agrees: {yes/no}." MS slot D (E15) and slot E (E10, E59) say that with
  no computed, agreeing check the row gives no direction reading.
- Missing fields: RPT T1 has a new column "cells with at least one tool call (share)", the supplement sheet's arm B
  field, with a fill note (wire log; other arms only if tools were offered, else n/a; descriptive). The supplement
  template points to it and now reads "raw p ... (one-sided; exploratory, unadjusted); Holm-adjusted (m = 3,
  exploratory)". MS slot F gained E56's tool-call share (unregistered description, RC1-3, or the line that it is not
  reported), and the FS E56 template has the matching optional clause.
- MS slot E now asks for "raw p (exploratory, unadjusted), Holm-adjusted p (m = 17, exploratory)" and the MDE at the
  achieved n (the cross-walk noted the MDE had no place in the slot text).

## 4. Label mismatches

- E08. The cross-walk's premise ("a loss count with no test") does not match the registration: REG:285 registers a
  one-sided exact binomial test of the loss rate against 0.01, with a Wilson interval and rule of three; its support
  predicate uses the Holm-adjusted p (REG:288). So the FS E08 sheet lacked fields, and E08 does enter the Holm step
  with a raw p. Fix: FS E08 gained an "Analysis (REG:285)" line, Fill fields (loss rate and Wilson CI, raw p, rule-of-
  three bound, Holm-adjusted p) and a matching template. Label: observed for the loss count; exploratory association
  for the test of the loss rate against 0.01 (FS "Label (slot E)" line; MS slot E).
- E31: not run / not estimable for the primary, as declared (status from the result file; exploratory association if
  the result file holds an estimate); observed for the secondaries.
- E43 and E63: not run / not estimable; registered not_run because the holdout stays sealed (OD-R8-1), confirmed from
  the run list.
- MS 6.1 vs slot E. Resolved toward 6.1: registered grades and outcome categories stay out of the main text. MS 6.1
  now names TR Section 7.2 as their place, and slot E points there instead of asking for "the registered outcome
  category as a historical fact".
- Table 11. New rows for deviation items 22 (E56, E57, E58), 23 (E02, E04, E07, E13, E29, E44, E48, E56, E57, E58,
  E59) and 25 (E13, E56, E57, E58), as the sheets cite them, plus a placeholder row "new" for a deviation added during
  or after the runs (beside its entry or slot and slot J). MS 4.5 gained one sentence saying that Table 11 also lists
  items 22, 23 and 25. Item 24 (funding source only) is cited by no sheet and has no row.

### 4.1 Change needed in technical report 7.2 (not made; another agent is editing that file)

1. State that TR 7.2 is the only place for the 17 contrasts' registered outcome categories (`support`, `null`,
   `contrary`, quoted as registered names) and their historical grades under DR, since MS 6.1 and slot E now point
   there.
2. Name its inputs per entry, from DR section 2: RJ `result.outcome`, raw p, the Holm-adjusted p and predicate from the
   R6-242 family table (FT; FS step 1.7 cross-checks it), fallback used, E39's M-2 robustness label and E26's
   file-level identity.
3. Name the not-run and not-estimable members (E31 if confirmed; E43 and E63 if confirmed from the run list) with
   p = 1 and the O-5 or O-6 wording.
4. Give E08's row both parts (loss count observed; binomial test exploratory association, Holm m = 17).
5. Keep the verb rules of MS section 1 and MS 9 item 18: no "supports" as a claim; every grade is a historical record
   of an exploratory run.

## 5. Final constraint checks

manuscript.md, recomputed offline with the `citations.py keys` regular expressions:

| Check | Result |
|---|---|
| Lines equal to `## 5. Results` | 1 |
| `r6` markers (any case) | 0 |
| HTML comments (`<!--`) | 0 |
| `[@key]` citations | 0 |
| Line endings | CRLF, 1,173 lines (was 1,155), 0 bare LF |
| Headings | 53 (unchanged) |
| Distinct DOI and arXiv identifiers | 158 (unchanged) |
| sha256, CRLF working copy | `1d6c306428324c7d95bcbb7f123a4d997174832f5cc299d14f76d5647cb322d7` |

rp031-report.md (LF, as before): sha256 `3f1b638f50cbd42c8ebe5d200991db7023031c3586d696184bd1d82f21145682`.
rev11-fill-sheets.md (LF, as before): sha256 `c124b4c3bfd2a73c300bfa2db293aab4c28fb743567a6594e640d869ccb9f26d`. Fill
and template bullets touched by the inserts were rewrapped to 120 columns; no wording changed in the rewrap.

`git diff` on the seven frozen files is empty. No commit was made (the caller commits).
