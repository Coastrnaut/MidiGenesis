# Data model: MG-1057

- **RepairResult**: `status` (repaired | refused), `code` (empty or repair.locked / repair.outside_scope /
  repair.no_target / repair.unavailable / repair.no_change), `violatedLocks` (sorted keys), `scopeChange` (text),
  `originalHash`, `repairedHash` (empty on refusal), `diff` (one line), `repaired` (optional Composition).
- **Repair preview (input, from the finding's extra JSON)**: `{kind: "set_end", note_id, end_tick, text}`.
