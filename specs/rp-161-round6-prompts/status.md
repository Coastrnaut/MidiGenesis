# Status: RP-161 Round 6 Spec Kit prompts

- 2026-12-03: all eight Spec Kit skills run (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
- Deliverable: docs/lab/round6/prompts.md: one file (owner 2026-12-03), 60 feature sections, each with the brief and eight prompts in skill order.
- Rendered by `python -I docs/lab/round6/tools/build_proposal.py`; `python -I docs/lab/round6/tools/validate_round6.py` reports 0 errors (60 features, 12 batches, 22 experiments, 60 prompt sections, 79/79 gapped reasons covered).
- Checklists 100% ticked; tasks all done. Quality-gate scan clean. No change under src/, CMake, tests/, specs for MG features or .autonomy/.
- Status: implemented, awaiting research-lead review; backlog until the owner starts Round 6.
