# Data model

**Toolchain** (JSON, keys sorted): `buildType`, `cmake`, `compiler`, `engineVersion`, `fpMode`, `platformSdk`, `python`,
`qt`, `sourceCommit`. Each is text of 1 to 64 bytes: a value, `unknown`, or `not_used` (only `qt`, `platformSdk`).
`missing` is the sorted list of the names whose value is `unknown`; shown, never stored.

**Version build**: `build` in the version's commit record: `cmake`, `platformSdk`, `python`, `qt`, `sourceCommit`. The
other four values are the MG-645 columns. Another key, a missing key or a value out of bounds is damage of the record.

**Audit build**: event `provider.audit.build`, payload `{"audit_id": n, "build": {all nine values}}`.

**History replay**: `versions[]` in order (state, reason, author, model, build number, music hash, replay hash),
`builds[]` (toolchain, missing, differs_from_running), `first_difference` or null.

States: `reproduced`, `differs`, `failed`, `not_replayable` (`initial`: the empty first version; `edited`: the plan is
detached; `no_plan`).

**Creation** (export settings): `seed`, `planSha256`, `parameters` (the other `mgl.*` entries), `servedModel`; null when not recorded.
