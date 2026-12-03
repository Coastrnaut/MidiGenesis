# Data model: Argument nodes

- **Claim node** (block in argument-map.md): claim (C##), task (RP-1xx), final_wording, warrant (because R1-R4 →
  claim), qualifiers, counterargument (register entry), response (rebuttal | concession), experiments (X# + result +
  direction for/against/limit), edges[], check (verdict, record link). State: pending → drafted → checked → aligned
  (manuscript) → closed (ledger). Reopened if WP1 changes the claim wording.
- **Edge**: from, to, relation (supports | depends-on | qualifies), justification; MUST appear in both nodes.
- **Pillar**: P1..P5, claims[], role; thesis = conjunction of pillars.
- **Adversarial record** (adversarial-review.md, round 2): node, reviewer, objections[], resolution per objection,
  verdict (pass | revise | concede).
