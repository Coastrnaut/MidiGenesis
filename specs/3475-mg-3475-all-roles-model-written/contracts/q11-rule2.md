# Contract: Q11 on rule-2 records

- `model_written_rule` absent: MG-1141 rule, all 12 existing cases unchanged.
- `model_written_rule` = 2: `generation.roles_offline_by_design` must be an array of strings
  ("record: missing generation.roles_offline_by_design" otherwise); an outcome of a listed role with source `offline`,
  calls 0 and no fallback is skipped; every other check is unchanged.
- any other value: "q11: fail record: unknown model_written_rule <n>".
