# Contract: official CHART reading (accept.py verdict key `official`)

The keys and labels are listed in [data-model.md](../data-model.md). Invariants:

1. official.chart = raw - w * (vr_step - min(vr_step, vr_o)), when both documents carry the term and its weight.
2. official.chart <= raw always. It equals raw when vr_step <= vr_o, or when the term is absent.
3. The goal cause appears exactly when official.above_goal is false. When official == raw (status "not widened" or
   "velocity_range absent") its text is today's, byte for byte: "CHART %.15f is not above 0.90". When the term is held,
   it reads "CHART %.15f is not above 0.90 (official reading, velocity_range held at O; raw %.15f)".
4. witness.margins.goal[0].observed is repr(official.chart). Its slack is official.chart - 0.90.
5. scores.*.chart and every other existing key are unchanged.
6. rule_hashes.rules contains id "VRO_242" with enabled true and blocking_mode true.
7. With --parents PARENTS.json, the contract's original must equal the title's registered row (id = title, source_sha256,
   midi_sha256); otherwise the verdict is "error". official.o_registered records the check.
8. The experiment runner's acceptance row carries `official` = {chart, raw_chart, above_goal, status} beside the verdict.
9. Without --parents: official.status is "not computed (O not checked)", official.chart is null, official.above_goal is
   false, the goal cause reads "CHART official reading not computed (O not checked: give --parents); raw <raw>" and the
   witness goal margin is status "missing", passes false. The verdict is never "strict pass".
10. Every official block is written with the VRO_242 row in rule_hashes (verdict and witness); run_rules() has it too.
11. An O the scorer refuses: verdict "inconclusive", causes ["O not scorable: <reason>"] (reason "hard gate failed
    (<codes>)" or the scorer's first line), official.status "not computed (O not scorable: <reason>)", official.chart null,
    above_goal false, raw_chart the final's CHART or null, rule_hashes with VRO_242; exit 3 like any non-strict verdict.
    A --batch on that O prints mg.accept.batch/1 with original.not_scorable, every candidate status "o_not_scorable",
    the same official status and strict verdict "inconclusive", top-level rule_hashes, and exits 0.
12. The registered parent list is read by id, source_sha256 and midi_sha256; every other field is ignored.
