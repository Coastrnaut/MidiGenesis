# Contract: scoped request builder and operations (MG-1109)

## Builder (mg_core)
`buildScopedRequest(const ScopedBrief&, ScopedMode) -> Result<ScopedRequest>`; errors `base_plan_missing`,
`scope_invalid`. Pure: same input, same bytes.

## Kit operations (MG-1043 registry)
| Operation | Version | Lock table | Request | Apply |
|---|---|---|---|---|
| `scoped_S` | 1 | L | stored S | plan path with locks; `refusal_code` |
| `scoped_S_nolock` | 1 | L0 copy | stored S bytes | plan path on the copy |
| `scoped_W` | 1 | L0 copy | stored W | plan path on the copy |

All three: transport only through `mg_real_run`; under dry-run and mock modes zero transport; mock refused as a
result under a registered mode. Refusals before send: `model_mismatch`, `effort_mismatch`, `request_too_large`,
`reserve_shortfall`, `consent_denied`.
