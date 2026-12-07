# Paper v2 pre-build (RP-184, 2026-12-05)

Built before the Round 6 evidence pack (R6-090) exists, so that the Paper v2 update after results land is
substitution and branch selection, and so that the grading rules were fixed before any result was seen. Nothing here
contains a Round 6 result. The manuscript (`../manuscript.md`, pinned to build f30c9b8d) is not changed by this
pre-build.

## Contents

| File | What it is |
|---|---|
| `decision-rules.md` | Preregistered rules: reason grade (G-1), claim aggregation (G-2), current flags (G-3), outcome rules for family reasons (O-1..O-6 with modifiers M-1..M-4), other entries (W, L, OPT, U-1), combination (C-1..C-4), round-level statement (RL-1), deviations (D-1), freeze (F-1). Frozen by sha256 in `specs/rp-184-paper-v2-prebuild/status.md`. |
| `regrade-worksheet.csv` | 80 reasons: current links, flags and grades, mapped entries, family, support predicate, rule ids, grade per outcome branch, empty result columns. |
| `regrade-worksheet.md` | The same, grouped by claim, with each claim's best and worst grade reachable by rule. |
| `sections-5-7-draft.md` | Paper v2 results (5), claim regrade (6) and discussion (7); numbers only as placeholders; one conditional branch per outcome. |
| `placeholders.md` | Every placeholder (486 tokens): schema source, field and producing entry or feature. |
| `redteam-brief.md` | Blind red team (four lenses) on the filled sections. |
| `factcheck-brief.md` | Two independent fact checks of every number and branch against the pack. |
| `deviation-log.md` | Empty log for departures from the rules (D-1). |
| `limitations-prerun.md` | Limitations known before the runs of record (design, named entries, run-dependent placeholders), for section 7.3 at fill time. |
| `equivalence-checklist.md` | Per-entry acceptance for the Round 7 experiment-code migration before the freeze: allowed inputs (no-peek), required matches, methods to port, pinned behaviours. |
| `rp031-protocol.md` | RP-031 exploratory paid pilot protocol (draft; frozen by a deviation-log row after MG-769 and the route items). |

Mapping (from the 42 frozen entries): 16 reasons are the family of a contrast entry and can be strengthened (C13-R1
has two members, E43 and E59); 49 reasons are listed by some entry but are the family of none and can only be weakened
or stay; 15 reasons are mapped by no entry and are unmoved by Round 6 (C02-R2, C04-R1, C04-R2, C05-R4, C06-R2, C07-R4,
C08-R3, C09-R3, C09-R4, C10-R2, C16-R2, C16-R4, C19-R1, C19-R3, C19-R4). The grade rules reproduce 20 of 20 round 2
claim grades. Reachable range by rule: only C04 can rise (B to A, via E47 on C04-R3 with a robust, reproduced
support); at worst, with every contrast contrary and every check failed but all narrowings applied, nine claims fall
to C and none to D.

## Order of use after R6-090

1. Confirm the pack is final: release-manifest.json present, reproduce outcome recorded, E26 and E39 results present
   (missing E26 or E39 is allowed; M-2 and M-3 then apply). Record the pack commit in `deviation-log.md`'s header
   note (not a deviation).
2. Confirm the placeholder field paths against the implemented JSON (they follow the prompts' prose wording; see
   ruling R-10). A renamed field is a mapping note, not a deviation.
3. Fill the empty result columns of `regrade-worksheet.csv` from the claim table, family table, result directories
   (deviations.md for fallback use), E39 and E26.
4. Apply `decision-rules.md` C-1 per reason and G-2 per claim; write `effect`, `reason_grade_after`,
   `claim_grade_after`. Any departure goes to `deviation-log.md` first.
5. In `sections-5-7-draft.md`, keep one branch per entry, substitute placeholders, fill section 6 from the worksheet.
6. Run `factcheck-brief.md` (two agents), correct to the pack, re-apply rules where a correction changes a branch.
7. Strip branch labels and rule references into `redteam/input.md`; run `redteam-brief.md` (four agents); answer each
   objection (a, b or c); an unanswered major objection sets its reason to D (C-4).
8. Move the filled sections into the manuscript, update claim-strength.md with a round 3 table, the paper's Table A1
   and `docs/lab/round6/paper-code-mismatches.md` as needed (outside this pre-build).

## Expected tail effort

About one working day of research-lead time after R6-090: steps 1-5 about 2-3 h (mostly substitution and branch
selection; 17 contrast and 25 other entries), step 6 about 1 h of agent time plus 30 min review, step 7 about 1-2 h of
agent time plus answering (depends on objections), step 8 about 1-2 h. No new analysis, rule or wording design is
expected in the tail.

## Conservative rulings for ambiguous frozen fields

Where the frozen entries, Conventions or claim-table rules leave a choice open, the rule takes the outcome that cannot
strengthen a claim:

- **R-1 Fallback methods.** The frozen fields say a fallback is used only as a logged deviation but not whether its
  result counts. A support reached through a fallback never adds a link (M-1); nulls and contraries still count.
- **R-2 Specification-curve labels (E39).** E39 never moves a claim, but its labels qualify supports: only `robust`
  gives a direct link, `mixed` or a missing label an indirect one, `fragile` none plus a concession (M-2).
- **R-3 Failed checks, censuses, verification checks and re-analyses.** These weights never move a claim; when their
  frozen contrary text narrows wording, the listed reasons are still flagged conceded (W-2), since a concession cannot
  strengthen. The listing is applied to every reason the entry lists because most contrary texts name claims, not
  reasons.
- **R-4 Contrast entries on reasons outside their family.** Every contrast entry's moves field names only its
  family, so other listed reasons can only be weakened (L-1, L-2).
- **R-5 Raw support that fails after Holm.** The claim-table rules do not name a status for it; it counts as "holds"
  (no link), never as support (O-2).
- **R-6 Null outcomes whose frozen null text reads "n/a" or "claim unchanged"** (for example E05, E06, E08): the null
  still flags the family reason conceded (O-3), with one sentence on the result at the stated MDE.
- **R-7 E26 rerun differences.** Any differing content file, or E26 missing for an entry, blocks a link from that
  entry (M-3).
- **R-8 Concessions and claim caps.** No Round 6 outcome lifts an existing concession, design-property flag or claim
  cap (G-5); only the research lead can, by a logged deviation.
- **R-9 Within-family conflicts.** A contrary member makes the reason fall regardless of supporting members (C-2),
  matching the claim-table rule that any contrary gives `measured: contrary`.
- **R-10 Schema field names.** The prompts describe result files, the family table, the claim table and the manifest
  in prose; the placeholder paths are named from that prose and must be confirmed against the implemented JSON
  (step 2) before substitution.
- **R-11 Reason grades.** claim-strength.md grades claims only; reason grades are derived with the same rubric and
  the derivation is calibrated to reproduce all 20 claim grades (G-4).

## Commit ids after the 2026-12-05 history rewrite (RP-187)

2026-12-05: engineering rewrote the repository history (owner-directed), so every commit has a new id; file content
is identical at the new ids except `.autonomy/evidence`, `.autonomy/checkpoints` and `.autonomy/logs`, which left the
history and are kept local only. RP-187 re-pointed the commit ids in research-owned files to the new ids at the same
length. Later the same day the owner directed that the frozen files be re-pointed too and the map deleted:
`docs/lab/paper/preregistration.json` and `docs/lab/paper/exp/x8-plan.md` changed only in their commit ids (one each;
map-substituted old bytes equal the new bytes) and their hashes were updated in `artifact-manifest.json` and
`exp/x8-results.json`. `decision-rules.md` cites no commit and keeps its sha256. Counts: `specs/rp-187-commit-repoint/status.md`.
