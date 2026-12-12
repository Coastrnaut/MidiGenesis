# Data model

| Item | Content | Rules |
| --- | --- | --- |
| Panel action | id, name, key, button | four: `compare.abToggle`, `compare.abPlay`, `compare.abStop`, `compare.abAccept` |
| Accept state | available or not, reason | not available without an opened candidate or without a branch the person can write to |
| Outcome | one sentence | set after each accept attempt; cleared when another pair is loaded |

No new stored record. An acceptance writes one version and one decision, as the decisions window does.
