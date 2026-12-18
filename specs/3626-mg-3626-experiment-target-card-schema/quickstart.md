# Quickstart: experiment target card (MG-3626)

Prerequisite: Release build of `mg_evidence` (agent preset `agent-ninja-release`).

1. `ctest --preset agent-ninja-release -R "^core\.experiment_card$"` → prints `card_test: OK`.
2. Add a card to a plan (see docs/cli/README.md, experiment section) and run `midigenesis experiment plan.json --workspace out/<run>`;
   each scored row in `result.json` carries `term_values`, `points`, `edit_fields` and `card_outcome`; the result has `card_sha256`.
3. Remove the card and rerun: the plan is accepted and the shortlist and 0.90 gate behave as before.
