# Data model: MG-3842

- **Scoped brief** (`mg.kit.scoped_brief/1` member `scoped` of a plan brief): prompt, description, hints {genre, tempo},
  base_plan (MGL text, required: else `base_plan_missing`), seed, scope {text, from_bar, to_bar, tracks} (must fit the
  base: else `scope_invalid`), lock_tracks (L).
- **Store record** (`mg.kit.scoped_store/1`, `<run>/requests/<brief>/store.json`): brief id, S and W request paths and
  `first_request_sha256`, `request_template_sha256`, S `scope_stripped_request_sha256`, base song sha256, L and L0
  sha256, X, G, K0. Written once; never rewritten.
- **Pins** (`mg.kit.pins/1`): model_pinned, effort, `t_s_sha256`, `t_w_sha256` (new members).
- **Attempt record fields** (FR-007): route, lock_table_sha256, request_template_sha256, context_sha256,
  regen_scope_sha256, first_request_sha256, paired_attempt_id, reply_kind, repairs, refusal_code.
- **Copy step** `kit.scoped.copy_unlocked`: tag `ablation`, lock table L0, never a candidate.
