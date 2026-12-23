# Data model: MG-3950

| Registered text | Older version | New version | Used by |
|---|---|---|---|
| `plan.system` | 4 (kit) | 6 | plan prompt 8 and 10 |
| `plan.system` | 5 (kit and guide) | 7 | plan prompt 9 |
| `songwriter.guide` | 2 | 3 | plan prompt 9 |
| `mgl.reference.songwriting` | 2 | 3 | plan prompt 9 |
| `songwriter.role.form_specialist` | 2 | 3 | nothing yet: role comments send version 2 (lead decision 2026-12-23, confirmed by research; the new one needs the owner's yes after MG-4444) |
| `songwriter.role.melody_specialist` | 1 | 2 | nothing yet: role comments send version 1 (lead decision 2026-12-23, confirmed by research; the new one needs the owner's yes after MG-4444; FR-003 only) |
| `plan.from_spec.system` | 1 | 2 | `mgl spec --prompt-version 2` |

| Plan prompt version | Is | Reference |
|---|---|---|
| 8 | 5 with corrected directions | as 5 |
| 9 | 6 with corrected directions | as 6 |
| 10 | 7 with corrected directions | as 7, with the ranges block |

Check options of a plan answer: a prompt version, default 2. Versions outside 1 to 10 count as 2.
