# Data model: MG-5008

No stored data. One table in memory:

| Field | Meaning |
|---|---|
| name | the command after `mgl` |
| valued | the options that take a value |
| flags | the options without one |
| run | the function of the command |

Rule: an option is in `valued` or `flags` exactly when the usage of the command names it.
