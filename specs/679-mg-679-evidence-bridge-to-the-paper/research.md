# Research: MG-679

- R1 Source of entries. Decision: freeze.load (the parser the runner uses), so ids, hashes, weights and families agree
  with the runner. Alternative: a second parser (would drift).
- R2 Status taxonomy. Decision: not_run / not_estimable / run from the result outcome (runner OUTCOMES). Rationale:
  matches the runner and the brief's "not run / not estimable / run".
- R3 Drift detection. Decision: byte equality of registry.json and registry.md with a fresh build, plus a row diff for
  readable messages. Alternative: hash only (unreadable failure).
- R4 Location. Decision: results/registry.json and registry.md beside the E-NN folders (the evidence the prompt names).
