# Data model: MG-4430

No new key and no new value. The group under `providers/local/`:

| Key | Range | Outside the range |
|---|---|---|
| `contextTokens` | 0 to 4194304; 0 = unknown | 0, this value only |
| `timeoutSeconds` | 0 to 900; 0 = the general timeout | 0, this value only |
| `supportsTools`, `supportsStructuredOutput` | "false" = off, everything else on | - |

`providers/limits/maxOutputTokens` (1 to 64000) is shared by all providers.

**Does not fit**: `contextTokens` is above 0 and not larger than `maxOutputTokens`. This is a state of two correct values, not a damaged one:
it is stored, read and shown.
