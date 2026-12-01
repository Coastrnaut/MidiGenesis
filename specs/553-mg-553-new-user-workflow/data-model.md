# Data model: MG-553

Additive to the MG-552 report (`mg.task.success.v1`):

- **Run.acceptance[]**: `{condition, status, evidence}`; condition is a short id (`no_credentials`,
  `workspace_before_compose`); status in `met | not_met | gap`; evidence non-empty text.
- Rules: `not_met` => run outcome `failed`; `gap` => at least one gap step in the run; the same condition appears at
  most once per run; every run of a journey lists the same conditions.
- **Host/credential evidence** (inside acceptance evidence text): credential reads and writes of the run.
