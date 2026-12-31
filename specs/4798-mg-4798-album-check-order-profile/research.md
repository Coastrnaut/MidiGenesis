# Research: MG-4798

## R1 Where the choice is decided
- Decision: an option of `checkArc`, set only by the two check commands.
- Rationale: export bundles and their pinned bytes stay; `album arc` already has its own rule.
- Alternatives: change `checkArc` for every caller (rejected: changes export bundle bytes).

## R2 Outcome of an uncounted rule
- Decision: new outcome `not_counted`, failures and detail still shown.
- Alternatives: `not_applicable` (rejected: means the rule could not run); hide the rules (rejected: hides information).
