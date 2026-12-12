# Data model: MG-1031

## Scanner profile

| field | Free text (`redactText`) | Connect (`redactKey`) | Credential (`redactSecrets`) |
|---|---|---|---|
| listed values | policy secrets + session secrets, >= 4 chars | the given key (trimmed) + session secrets | caller list (trimmed, >= 4) + session secrets |
| families | JSON credential, `sk-ant-`, third-party, bearer, api-key form, e-mail, paths | `sk-ant-`, bearer | `sk-ant-`, bearer, `x-api-key` |
| `sk-ant-` minimum | 8 of `[A-Za-z0-9_-]` | 0, token to end set | 4 of `[A-Za-z0-9_-]` |
| bearer | `Bearer` (any case) ws+ then >= 8 of `[A-Za-z0-9._~+/=-]`; whole replaced | `bearer` + one space, token to end set; prefix kept | `bearer` ws+ kept, `[^\s"',;]+` replaced |
| token end set | class-based | whitespace `"` `'` `,` `}` | class-based |
| placeholder | `[secret]`, `"[secret]"`, `[email]`, `[path]`, `[long token]` | `[REDACTED]` | `[REDACTED]` |
| long-run rule | yes (> 256) | no | no |
| size limit | 8 MiB -> withheld text | 8 MiB -> marker only | 8 MiB -> marker only |
| Unicode rules | FR-006..FR-008 | FR-006, FR-007 (bearer ws) | FR-006, FR-007 |

## Redaction report (unchanged struct)

`secrets`, `emails`, `paths`, `personal`, `trackNames`, `charsBefore`, `charsAfter`, `truncated`. A long run counts one
secret; the withheld text counts one secret and resets the other counts of the pass (as today).

## Parity case

`id` (stable text), `input`, `tags` (families present, `new_rule` when a FR-003/006/007/008 fragment is present),
`old_output`, `new_output`, `planted` (values that must not survive when the old output removed them).

## Difference report row (`differences.tsv`)

`id<TAB>reason<TAB>old_output<TAB>new_output` (outputs escaped: `\t`, `\n`, `\\`). The expected list
(`tests/fixtures/privacy/mg1031-expected-differences.tsv`) has `id<TAB>reason`; generated cases are summarised by tag
(`generated:<tag>` rows with counts) rather than listed one by one.
