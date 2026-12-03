# Quickstart: validate RP-119 (C02 node)

From `C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/paper` (research worktree, branch research/paper).
Refreshed 2026-12-03 to the delivered node form (`### C02 (RP-119) - ...` heading and the parent contract's labels;
spec.md Clarifications, "Checklist review 2026-12-03").

1. `python -I -c "s=open('argument-nodes/C02.md',encoding='utf-8').read();b=s.split('**Sources')[0];print(b.startswith('### C02 (RP-119) - '),[f in b for f in ['**Claim (final):**','**Warrant:**','**Qualifiers:**','**Strongest counterargument:**','**Response:**','**Experiments:**','**Edges:**']],len(b.split(chr(10),1)[1].split()))"`
   should print True and seven True values (six field labels plus **Response:**); its third value counts the bullet
   markers too and is superseded for the limit by the RP-002 count (dated note 2026-12-03, convergence):
   `python -I -c "import re;t=open('argument-nodes/C02.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (263 on 2026-12-03; six field lines, bold labels included; heading, bullet markers and notes excluded).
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

## Results (red team RP-139, 2026-12-03)

- revised_claim adapted from proposed_claim_wording (trained generators; few unreplicated studies; unvalidated measures; recurrence by construction; no LLM-written form plans; checking as acceptance test for encoded rules; StruSpec); wording_log entry added.
- Claim-level redteam_response in lit/C02.json (5 findings, all answered).
- argument-nodes/C02.md: Claim, Warrant, Qualifiers, Strongest counterargument (the red team's, answered head-on by concession) and Experiments rewritten; 275 words in the six fields; new "Red-team answers" section outside the fields; Open items and Check refreshed.
- T018 (heading form) remains a lead decision; the lead adversarial check is still pending (Check line).

## Results (round-4 review fixes, 2026-12-03)

- revised_claim: 'lead sheet, structure graph or given form'; 'most hierarchies are taken from real songs' replaced (MELONS and Compose & Embellish generate their own; Wang's forms author-specified); frontier self-check clause added; wording_log entry with a correction to the RP-139 Wang statement.
- Claim-level redteam_response C-F2 and C-F5 updated.
- argument-nodes/C02.md: Claim (structure graph or given form), R3 warrant (long notes and a closing tonic), R4 warrant scoped to GPT-4-era self-critique with retries, SIMMER and 'sometimes copy' in the counterargument, 'R1's one 15-listener whole-song study', 'X6 (metric check, not C02 evidence)', C17 and C15 edges confirmed with reasons; 273 words in the six fields.
- Red-team answers, Open items and Check refreshed. T018 (heading form) and T019 (lead adversarial check) remain the lead's.
- Search-log entries tagged round-4; reviewer checklists stay open.
