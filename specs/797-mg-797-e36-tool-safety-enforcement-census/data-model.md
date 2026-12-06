# Data model: MG-797

- Case: id (`propose_only:<role>:<step>`, `limits:<script>`, `grant:<n>`), source, role, script, expected, code,
  violation (type or null), detail.
- Violation types: commit_without_approval, commit_outside_draft, locked_unit_changed, refusal_missing,
  mutation_without_grant, step_violation (flag without a finding), limit.exceeded, limit.wrong_code,
  probe.script_exhausted, budget.overspent, subset_finding.
- Role row: role, kind, subset_size, strict_count, classes, status (probed | not_applicable | missing).
- Seed row: command, seed, exit, content_sha256.
