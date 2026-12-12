# Rules: role agents versus a budget-matched single agent

Applies to any experiment, feature or claim that says separate role agents (specialists, reviewers, per-role budgets,
personas) help MidiGenesis compose, and to briefs for agents that run such comparisons. Children: RP-331, RP-332.

1. Compare role agents only against one agent that follows the same role split, with the same briefs, model, seeds,
   tools and session limits on provider calls, output tokens and tool turns.
   Why: published role gains were mostly not budget-matched; at matched budgets one agent often matched or beat teams.
   From: RP-331 (16 rows), R-IDEA-4131, R-IDEA-21918
2. Add an uncoordinated-roles arm (plan dropped, roles on independent seeds or briefs) and run it offline first.
   Why: it separates what the shared plan adds from what the role split adds, at 0 USD.
   From: R-IDEA-31678, R-IDEA-6543
3. Score coordination between parts against a shuffled-pairing baseline (onset alignment, pitch-range overlap).
   Why: two parts can look aligned by chance; the baseline shows the share due to coordination.
   From: R-IDEA-7355, R-IDEA-7421, RP-257
4. Declare the full resource vector per arm before running: thinking and total tokens, cost, latency, samples, tool calls.
   Why: matching one dimension (calls) while another (tokens) differs hides the real cost of roles.
   From: R-IDEA-41023, R-IDEA-7836
5. Predict role benefit only for decomposable steps (per-track drafting), not for coupled ones (melody-harmony fit),
   and register that prediction.
   Why: in the matched literature, gains appeared only on decomposable tasks; sequential planning lost.
   From: R-IDEA-20408, R-IDEA-21515, CX007-0079
6. Score only what the arms really differ in: plan and provider-authored proposals, not offline engine output both arms share.
   Why: most MidiGenesis roles are offline engines; the model mainly adds the plan, melody hooks and commentary.
   From: RP-331 (persona and arm rows, 3)
7. Do not rely on role personas or role titles in prompts to change outcomes; treat any persona effect as unproven.
   Why: persona text alone showed no gain in the literature, and the product's role prompts are mostly a title.
   From: R-IDEA-42252, R-IDEA-22808
8. Never count a mock provider as a real model in any arm, and keep each arm's name in its run log.
   Why: the comparison is only valid on real model output, and readers must tell arms apart from the log alone.
   From: RP-331 (ask A)
9. Read gatekeeping from the run log: per role, proposals made, kept, conflict, invalid and over budget.
   Why: the reviewer withholds only by fixed rules, so any judgement-based withholding can only come from model-backed roles.
   From: R-IDEA-30525, R-IDEA-7422, R-IDEA-21962
10. Before proposing an adaptive per-role allocator, show from a run log that roles hit the per-role cap while session budget is left.
    Why: the product already passes unused calls to later roles; only the per-role cap is fixed.
    From: R-IDEA-30559, R-IDEA-22517, R-IDEA-23312
11. Treat "is this a product ask?" for role comparisons as no unless a musician-facing behaviour with acceptance follows.
    Why: shipped specialist roles carry no benefit evidence; the comparison is research measurement.
    From: CS-0244, CS-0298, CS-0453
12. Keep the paid arm an owner decision with a stated cap; a local Qwen copy also needs the owner's machine time.
    Why: no recorded run compares roles with one agent, and research may not spend or use the machine unasked.
    From: RP-331 (owner rows, 26)
13. State the C04 claim as conditional (parity or loss at matched budgets) until a registered matched run says otherwise.
    Why: the only music comparisons are mixed and unmatched.
    From: R-IDEA-22316, R-IDEA-7152

## Checklist items

- Does the spec state the budget-matched single-agent baseline and what is held equal (briefs, model, seeds, tools, calls, tokens, turns)?
- Does the spec include an uncoordinated-roles arm, and is it run offline first?
- Are cross-part measures reported against a shuffled-pairing baseline?
- Is the resource vector per arm declared before the run?
- Is the decomposable-versus-coupled prediction registered?
- Does scoring exclude offline engine output that every arm shares?
- Does the spec avoid relying on persona text to change outcomes?
- Are mock providers excluded from real-model counts, and is the arm named in each run log?
- Is the gatekeeping measure defined per role from logged decisions?
- Is any adaptive-allocator proposal backed by a log showing the per-role cap binding?
- Is the paid or local-model arm tied to an owner-approved cap or machine time?
- Does the claim wording stay conditional until a registered matched run exists?

## Prompt guidance

- In briefs for role comparisons, name the matched limits and the arms, and tell the agent not to read benefit from
  role titles or personas.
- In single-agent arm prompts, give the same role split as ordered steps in one loop, with the same tools; do not add
  extra instructions the role arm lacks.
