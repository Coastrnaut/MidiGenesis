# Quickstart: validate RP-119 (C02 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import re;s=open('argument-nodes/C02.md',encoding='utf-8').read();b=s.split('**Sources')[0];print([f in b for f in ['**Final wording','**Warrant','**Qualifiers','**Counterargument','**Experiments','**Edges']],len(re.findall(r'\S+',b.split('## C02',1)[1])))"`
   should print six True values and a word count of 275 or fewer.
2. Compare each cited work in the node with `claim-evidence-matrix.csv`. Each must be counted, or marked provisional.
3. Each X number in the node must match `experiments.md`.
4. `git status --short docs/lab/paper/argument-map.md` should show no change from this feature.

## Results (2026-12-03)

- docs/lab/paper/argument-nodes/C02.md written: 6 fields, 275 words; X numbers match experiments.md (X6 24/24 and 19/24; X1 60/60; X2 24/24 vs 6/24).
- Edge conflict with the C01 node flagged for the lead. Status: implemented, awaiting the lead's adversarial check.

## Results (round-3 fixes, 2026-12-03)

Applied review-round3-C02 node_review and claim_wording (T020-T024):
- lit/C02.json revised_claim tail: "evidence for automatic checking comes mostly from non-music planning; one music preprint (StruSpec) shows verifier feedback improves repair of LLM-written music programs, without a self-critique comparison".
- argument-nodes/C02.md: qualifiers now "R1's one direct study uses a lead sheet, not a form plan" and "R4's one music study has no self-critique arm"; X2 marked post hoc; edges "relates to C01 (...; evidence independent)" and "relates to C03"; Open items refreshed to the round-3 outcome. Word-neutral: 275 words in the six fields (fractions written as 24/24 etc. to absorb the longer qualifiers).
- T017 (C01 edge) resolved by the review's recommendation: "relates to" in both nodes; the C01 node and the C03 node are the lead's to align when merging (noted under Open items).
- T018 (heading form) and T019 (lead adversarial check; red team RP-139 running) remain open for the lead.
- Search-log entry "RP-119 round-3 fix". The reviewer checklist stays open.
