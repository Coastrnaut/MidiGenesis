# CLI contract (MG-001 subset)

| Invocation | stdout | exit |
|---|---|---|
| `midigenesis --version` | `midigenesis <semver>` | 0 |
| `midigenesis` | usage text | 2 |
| `midigenesis <unknown>` | usage text | 2 |
| `midigenesis_studio --smoke-test` | (window shown, auto-quit) | 0 |

Later features extend this contract (MG-121); these rows must remain stable.
