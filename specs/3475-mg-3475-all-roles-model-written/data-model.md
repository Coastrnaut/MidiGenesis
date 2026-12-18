# Data Model: MG-3475 (aisong result.json)

- `generation.model_written_rule`: integer, 2 for records written from this feature on; absent = rule 1 (MG-1141).
- `generation.roles_offline_by_design`: array of role names, today `["revision_specialist"]`.
- `generation.all_roles_model_written`: true iff at least one outcome, no outcome fell back, and every outcome has
  source `model`, except outcomes whose role is listed, with source `offline`, `calls` 0 and `fallback` false.
- `final.all_roles_model_written`: same value (unchanged position).
