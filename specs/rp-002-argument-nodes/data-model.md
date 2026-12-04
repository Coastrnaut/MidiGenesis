# Data model: Argument nodes

- **Claim node** (file docs/lab/paper/argument-nodes/C##.md, linked from the argument-map.md status table; storage
  decision 2026-12-03): claim (C##), task (RP-1xx), final_wording, warrant (because R1-R4 →
  claim), qualifiers, counterargument (register entry), response (rebuttal | concession), experiments (X# + result +
  direction for/against/limit), edges[], check (verdict, record link). State: pending → drafted → checked → aligned
  (manuscript) → closed (ledger). Reopened if WP1 changes the claim wording.
- **Edge**: from, to, relation (supports | depends-on | qualifies), justification; MUST appear in both nodes.
- **Pillar**: P1..P5, claims[], role; thesis = conjunction of pillars.
- **Adversarial record** (lit/review-round*-C##.json `node_review` + closure, indexed one line per claim in
  adversarial-review.md "Round 2 (node checks)"): node, reviewer, objections[], resolution per objection,
  verdict (pass | revise | concede).
