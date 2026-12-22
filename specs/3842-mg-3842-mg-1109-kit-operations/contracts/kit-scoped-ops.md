# Contract: scoped kit operations

| Operation | Version | Mode tag | Input | Output |
|-----------|---------|----------|-------|--------|
| `scoped_s` | 1 | M1, paid | stored S request, base with L | song.mid, or refused with the plan path's code |
| `scoped_s_nolock` | 1 | M3, paid | stored S bytes unchanged, copy L0 | song.mid (ablation) |
| `scoped_w` | 1 | M2, paid | stored W request, copy L0 | song.mid (ablation) |

Refusal codes before send: `base_plan_missing`, `scope_invalid`, `model_mismatch`, `effort_mismatch`,
`request_too_large`, `request_differs`, `template_mismatch`. After a reply: the plan path's code verbatim (for example
`ws.service.locked`). Modes allowed in tests: `dry_run`, `mock`. Spy `sent` stays 0 in both.
