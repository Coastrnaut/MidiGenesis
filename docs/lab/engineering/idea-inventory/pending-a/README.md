# Pending a-rows: specified, not implemented (pending-a, pass 001)

Review lane, static reading only (no builds, no ledger edits, no MG ids allocated). Context: steer.md 11.7.69 (Codex),
item "group the pending rows by MG id, keep each row's acceptance link, amend only for missing scope or a missing
discriminating test". Inputs: every `reader-receipts/claude-ledger-crosswalk*.tsv` row whose binding starts with `a`,
with `verdict_spec` yes and `verdict_impl` no. Ledger: `.autonomy/ledger.json` at this branch (origin/review/discovery
064db2fb2). Acceptance texts: ledger `acceptance` fields and backlog.md Part B section 6.2 (`R8Fnn-ACnn`, cited by line).

## Files

| File | What it holds |
|---|---|
| `by-mg-001.tsv` | One row per pending reader row, grouped by MG id: ledger state and attempts, row reference, the reader's acceptance text, the acceptance link (AC id with backlog.md line, or the ledger acceptance and test name), the verdict, and the cited test or the amendment id |
| `amendments-001.tsv` | The drafted amendment rows: proposed AC text, input, expected result, one passing fixture and one failing (planted) fixture, placement note |
| `partial-blocked-001.tsv` | The a-rows with `verdict_impl` unknown, kept apart; blocked items marked |
| `mg-293-amendment-draft.md` | Task 2: MG-293 keyboard-only precondition draft |
| `am-1061-rc.md` | AM-1061-RC (steer.md 11.7.88-11.7.90): MG-1061 right-context check, two trials with disjoint approach-note sets, four planted arms |

Verdicts in `by-mg-001.tsv`:
- `covered`: the acceptance (ledger text, a Part B AC, or the named test in the feature's existing spec folder) names an
  input and an expected result that tell this row's success from its failure. The cited line is given.
- `amend`: the scope covers the row but no discriminating test is named, or the scope does not cover it; the amendment
  id points into `amendments-001.tsv` (kind `no-discriminating-test` or `scope-missing`).
- `covered+amend`: the main clause is covered (cited) and one further testable clause needs an amendment.
- `covered-part`: the covered clause is cited; the remaining inferred clauses conflict with an owner decision quoted in
  the item's scope, so no amendment is drafted (routed to new-item review).

No failure is recorded anywhere: every amendment is a proposed test. Where a reader row claims present behaviour
("passes the guard today"), the draft says the claim is unobserved.

## Counts (Task 1)

| Measure | Count |
|---|---|
| Pending rows (a, spec yes, impl no) | 197 |
| MG ids they bind to | 96 (all ledger state `pending`, 0 attempts) |
| Rows covered by a named discriminating test | 145 (144 covered, 1 covered-part) |
| Rows needing an amendment | 52 (40 amend, 12 covered+amend) |
| Amendment rows drafted | 54, on 38 MG ids (47 no-discriminating-test, 5 scope-missing, plus AM-01b and AM-02b from Codex 11.7.77) |
| a-rows with verdict_impl unknown (partial) | 6 rows: MG-792 x2, MG-807 x1 (pending, 1 attempt, no gate evidence); MG-876 x3 |
| Blocked | 1 MG id (MG-876, ledger state `blocked`), 3 rows |

Not in scope of this pass, listed so nothing is lost: one a-row with spec no and impl yes
(`claude-ledger-crosswalk-001.tsv:6`, E-IDEA-0001, MG-631); 16 rows bound `pending-codex-reread` in
`claude-ledger-crosswalk-codex-015.tsv` (no verdicts yet).

## Counts (Task 2, MG-293)

One draft (`mg-293-amendment-draft.md`): fixed start state S0, a 12-step documented focus sequence, a completion condition,
a step budget (proposed: at most 60 steps, at most 15 per hop, never more than the frozen count), and acceptance rows
K-01..K-07 plus optional K-08, each with a passing and a planted failing fixture. MG-293 is passed, so by cycle-time
rule 8 it lands as a new item citing MG-293 or as a case under R8F23-AC03 (MG-1076); no id allocated.

## Difference from the Codex counts

Codex 11.7.69 cites 837 pending, 9 partial and 4 blocked (MG-876, MG-135). Those figures come from the research
kept-a split in steer.md 11.7.68 (a(i only) = 850 research rows, on research/paper), not from the engineering
`claude-ledger-crosswalk*.tsv` files read here. In these files the counts are 197 pending, 6 partial/unknown and 3
blocked rows (MG-876 only; MG-135 does not appear). The research split needs the same pass on its own file.

## Notes on placement

- E-entries (MG-773..MG-813) are frozen registered protocols. Amendments AM-01..AM-04 are written as product tests or
  pre-analysis integrity checks beside them, never as protocol edits.
- Cycle-time rule 8: none of the 38 MG ids here has passed, so the amendments can land in the item's own spec at
  specify time (or the amendment window). The MG-293 draft is different (passed item, see its file).
- AM-21 and AM-26 share the shape of the MG-293 keyboard draft; R8F23-AC03 (MG-1076) is the natural common home.
