# Data model: MG-3768

## Built-in plugin entry

| Field | Meaning |
|-------|---------|
| name | plugin name without the `@builtin` suffix, for example `cc-plugin-agents-md` |
| firstSeen | Claude Code version the name was first observed on (`2.1.332` or `2.1.353`) |

Order: by firstSeen, then name. Validation: names match `[a-z0-9-]+`; no duplicates (unit test).

| name | firstSeen |
|------|-----------|
| cc-plugin-agents-md | 2.1.332 |
| cc-plugin-plugin-authoring | 2.1.332 |
| cc-plugin-privacy | 2.1.332 |
| cc-plugin-flag | 2.1.353 |
| cc-plugin-flag-gate | 2.1.353 |
| cc-plugin-verbs | 2.1.353 |

## Settings text

One string, see [contracts/settings-text.md](contracts/settings-text.md). Derived from the list; no state.
