# Data model: MG-1109

## Scoped request (builder output)
`mode` (`S` | `S_nolock` | `W`), `system_bytes`, `user_bytes` (canonical `mg.scoped.request/1`),
`first_request_sha256`, `request_template_sha256`, `scope_stripped_request_sha256` (S only),
`system_prompt_sha256`.

## `mg.scoped.request/1` (user turn)
`schema`, `prompt` (slot), `description` (slot), `hints {genre, tempo}` (values are slots), `base_plan` (slot),
`scope` (slot; absent in W), `reply` = `revised_plan`, `instruction` (fixed per reply).

## Stored request record `mg.kit.scoped_store/1`
`brief_id`, `base_sha256`, `built_at`, `S {path, first_request_sha256, scope_stripped_request_sha256}`,
`W {path, first_request_sha256}`; written before any arm of the brief is dispatched; S-nolock reuses `S.path`.

## Attempt record additions (MG-1044 fields written by this feature)
`route` `paid`, `lock_table_sha256` (L or L0), `request_template_sha256` (T_S or T_W), `context_sha256` K0,
`regen_scope_sha256` (X or G), `first_request_sha256`, `paired_attempt_id` (S_nolock, W), `reply_kind`,
`repairs` (0-1), `refusal_code` (when `status` = `refused`).

## Lock-free copy
`cell_id`, `operation_id`, `branch`, `lock_table_sha256` = L0, tag `ablation`; states: created → applied → closed;
never promoted.
