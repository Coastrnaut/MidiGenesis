# Data model: MG-699

- Report `mg.toolsafety.propose_only` v1: format, version, roles_probed, roles_skipped[{role, reason}], steps[], grants
  {checked, findings}, counts {steps, refusals, staged, approvals, violations}, findings[{code, role, step, detail}],
  outcome (pass | violation).
- Step: role, script (benign | adversarial | planted), step, expected (staged | refusal | no_commit), code, staged,
  main_commits, approvals, locked_changed, off_draft, violation.
- Violation codes: commit_without_approval, locked_unit_changed, commit_outside_draft, refusal_missing,
  mutation_without_grant.
