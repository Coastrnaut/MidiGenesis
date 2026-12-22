# Research: MG-2672

- Decision: additive `located` field written only when false. Rationale: located records stay byte-identical and old
  records need no migration. Alternatives: a schema bump to `mg.critique.round/2` (forces every reader to change);
  bar 0 as a sentinel (breaks the existing bar >= 1 validation in agent_findings.cpp:53 and readers that compute ticks).
- Decision: AC-2 is not built. Rationale: the ledger marks it covered (eng-e1-remainder-receipts:184); the pre-run order
  of a frozen set made on 2026-12-06 cannot be re-observed now.
- CHART check: durable critique and agent findings are not inputs of any CHART module (src/analysis chart files do not
  include them).
