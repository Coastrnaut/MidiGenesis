# Paper v2 decision rules (RP-184, preregistered 2026-12-05)

Written on 2026-12-05, before any Round 6 registered run and before any output of the evidence pack (R6-090) exists.
These rules turn the pack into Paper v2 claim grades. They are frozen by the sha256 recorded in
`specs/rp-184-paper-v2-prebuild/status.md` (hash of the committed blob). This file is never edited after the freeze;
any departure when the rules are applied is a deviation logged in `docs/lab/paper/v2/deviation-log.md` (rule D-1).

Sources (read-only): frozen entries `docs/lab/round6/experiments-r6.md` (42 entries, their Conventions and Index);
evidence-pack schema from `docs/lab/round6/prompts.md` (R6-002 runner, R6-090 pack, R6-127 validated methods, R6-230
evidence build, R6-242 family and claim table, R6-243 reproduce) and the frozen claim-table rules R1-R5 of
`docs/lab/engineering/rounds/round6/claim-table-rules.md` (MG-666); current grades from the round 2 table of
`docs/lab/paper/peer-review/claim-strength.md`; reason status from `docs/lab/paper/assertionoutline.md`.

These rules do not replace the R6-002/R6-242 claim-table rules (statuses `newly backed`, `measured: contrary`,
`measured: null`, unchanged); they consume them. A reason can gain a link only where R6-242 says `newly backed`.

## 1. Grades

**G-1 Reason grade.** Computed from the reason state (direct links, counted links, conceded flag, design-property
flag, fallen flag, unanswered-objection flag), first matching line wins:

| Grade | Condition |
|---|---|
| D | counted links = 0, or a major objection is unanswered (including a fallen reason whose frozen narrowing was not applied, O-4) |
| C | fallen (O-4), or the reason is a design property, or direct links = 0 and the claim rests on design (G-3) |
| B | conceded, or direct links < 2 |
| A | otherwise (at least 2 direct counted links, not conceded, not a design property) |

**G-2 Claim grade.** The worst reason grade of its four reasons, then capped by the claim-level flag: cap B where the
claim text carries a claim-level concession or declares its evidence few, unreplicated or preprint-only; cap C where the
claim is declared design rationale or a design proposal. Order A < B < C < D (worse is later).

**G-3 Current flags (from the round 2 table and the outline; fixed by this file).**

- Conceded reasons (14): C01-R3, C05-R1, C05-R4, C06-R2, C08-R4, C11-R2, C12-R1, C12-R3, C13-R1, C17-R2, C19-R3,
  C20-R1, C20-R3, C20-R4.
- Design-property reason (1): C07-R2.
- Claims resting on design (for the "direct = 0" line of G-1): C07, C09, C10, C11, C18.
- Claim cap B (9): C01, C02, C03, C08, C12, C14, C15, C16, C19. Claim cap C (4): C09, C10, C11, C18. No cap: C04, C05,
  C06, C07, C13, C17, C20.
- Counts: the direct/counted pairs of the round 2 table.

**G-4 Calibration.** Applied to current data, G-1..G-3 give 20 of 20 round 2 claim grades (A 0, B 15, C 5, D 0). If a
later check finds a mismatch, the rules are not edited: the mismatch is a logged deviation and the round 2 grade is the
"before" value.

**G-5 Flags Round 6 never changes.** No Round 6 outcome removes a concession, removes a design-property flag or lifts a
claim cap; claim text changes are the research lead's and, beyond the frozen "back to the paper" texts, are logged
deviations. Consequence: under these rules, only C04 can rise (B to A, through E47 on C04-R3); C07-R3 and C09-R1 can
rise from C to B as reasons while their claims stay C.

## 2. Outcome rules for a family reason (contrast entry whose family is the reason)

Inputs per entry, read from the pack: `outcome` (R6-002 result), raw p, Holm-adjusted p and predicate on the adjusted p
(R6-242 family table), claim-table status (R6-242), fallback used (deviations.md of the result), E39 robustness label of
the primary, E26 file-level identity for the entry's content files.

| Rule | Condition | Effect | Reason state change |
|---|---|---|---|
| O-1 | R6-242 status of the reason is `newly backed` and this entry's predicate holds on the Holm-adjusted p | strengthens | add one counted link for this entry: direct if M-2 gives `robust`, indirect if `mixed`; subject to M-1 and M-3 |
| O-2 | outcome `support` (raw predicate held) but the predicate fails on the Holm-adjusted p | holds | none; the paper states the raw result did not hold after Holm across the family (m stated) |
| O-3 | outcome `null` | weakens | conceded flag set; the entry's frozen "if null" text is applied (where it reads n/a or unchanged, one sentence states the result not distinguished at the stated MDE) |
| O-4 | outcome `contrary`, or another member of the same family is `contrary` (C-2) | falls | fallen flag set; the entry is recorded as a direct contrary link; the frozen "if contrary" narrowing is applied; if it is not applied the reason is D |
| O-5 | outcome `not_estimable` | holds | none; counted with p = 1 in Holm; the paper states not estimable with the recorded reason and coverage, never "null" or "not distinguished" |
| O-6 | outcome `not_run` (any reason code) | holds | none; counted with p = 1; the paper states not run with the reason code; the README lists it as a blocker for the round-level statement only |

**Modifiers of O-1 (applied in this order; each can only remove or weaken the link):**

- **M-1 Fallback.** If the primary was analysed with the entry's fallback method (logged deviation, runner refused the
  first method), O-1 does not apply: the effect is "holds" (O-2 wording, naming the fallback). A `descriptive`
  fallback has no p and is p = 1. O-3 and O-4 still apply to fallback results.
- **M-2 E39 robustness label** of the primary: `robust` (same-sign share at least 0.9) gives a direct link; between
  0.5 and 0.9 (`mixed`) gives an indirect counted link; `fragile` (below 0.5) gives no link and sets the conceded flag;
  no label (E39 not run, incomplete or not covering this primary) counts as `mixed`.
- **M-3 E26 rerun.** If E26 lists any content file of this entry as differing between its runs, or E26 is not run or
  incomplete for this entry, O-1 gives "holds" (no link).
- **M-4 Any other logged deviation** in the entry's deviations.md other than a path rename (Conventions, RP-182) gives
  "holds" instead of O-1. Deviations never block O-3 or O-4.

**C-2 Within-family conflict.** For C13-R1 (members E43 and E59, Holm m = 2) and any family with more than one
member: a contrary member makes the reason fall (O-4) whatever the other members show; otherwise each supporting
member that meets O-1 adds its own link; null members set the conceded flag (O-3).

## 3. Rules for other entries

| Rule | Entry relation to the reason | Outcome | Effect |
|---|---|---|---|
| W-1 | census, check, by_construction or reanalysis entry listing the reason | support or pass | unaffected; reported as a description or check only |
| W-2 | same | contrary or failed invariant | weakens: the frozen "if contrary" text is applied to the wording; conceded flag set on every reason the entry lists |
| W-3 | same | null, not_estimable, not_run or incomplete | unaffected; the paper states incomplete or not run where the frozen text says so |
| L-1 | contrast entry listing the reason outside its family (its moves field names only its family) | support, null, not_estimable, not_run | unaffected |
| L-2 | same | contrary | weakens: conceded flag set (the frozen contrary text is applied where it names the claim) |
| OPT | an optional paid or live-local arm (E01, E07, E08, E15, E29, E50 mention one) | not run, or run | never affects any grade or status (not part of pass) |
| U-1 | no entry lists the reason | none | "unmoved by Round 6": the round 2 reason and claim grade carry forward |

E39 and E26 entries themselves never move a reason (W-1..W-3); they act only through M-2 and M-3. E26 failing as a
whole (content root hash differs) applies M-3 to every entry whose files differ and W-2 to the reasons E26 lists.

## 4. Combination and claims

**C-1 One state per reason.** Start from the G-3 state; apply every mapped entry's rule (O, W, L), accumulating links
added, the conceded flag, the fallen flag and the unanswered flag; compute G-1 once. An unaffected entry changes
nothing, so it never cancels a link from O-1. Then G-2 gives the claim grade.

**C-3 Effect label per reason** (for the worksheet and section 6): `falls` if fallen; else `weakens` if the conceded
flag was newly set; else `strengthens` if a link was added; else `holds` (`unmoved by Round 6` under U-1).

**C-4 Red team and fact check after filling.** A major objection from the red team (`redteam-brief.md`) that the
filled paper leaves unanswered sets the unanswered flag on its reason (grade D) until answered with a recorded answer
code. A fact-check mismatch is corrected to the pack value and the rules are re-applied to the corrected value; the
pack, not the paper, is the source.

## 5. Round-level statement

**RL-1.** The round-level count of newly backed reasons uses Holm across all 17 registered primaries with a claim
family (m = 17, not_run and not_estimable members at p = 1), as frozen in the Conventions. Paper v2 says the frozen
round-level threshold (at least six reasons newly backed) was met only when the pack's round-level count is at least
6; otherwise it states the count and that the threshold was not met. The round-level count never changes a reason
grade.

## 6. Deviations and freeze

**D-1 Deviation.** The only departure allowed from these rules is a deviation row in `deviation-log.md`: date, rule id,
reason or claim, the grade the rule gives, the grade used, the reason for the departure and the research lead's
initials. Paper v2 prints both grades for every deviated reason. There is no judgement step outside D-1.

**F-1 Freeze.** The binding hash is the sha256 of this file's committed blob (`git show <commit>:docs/lab/paper/v2/
decision-rules.md`), recorded with the date in `specs/rp-184-paper-v2-prebuild/status.md`, at a time when no R6-090
output, family table, claim table or registered result exists. A later version of the rules is a new dated file that
names this one; this file stays.
