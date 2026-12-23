# Data model: MG-4045

**Offer** (in memory, at most one, in the session service)

| Field | Meaning |
|---|---|
| title | the plan's title, "untitled" without one, at most 40 characters and then "..." |
| text | the plan text that was checked |
| song | the song it was checked against |

States: none → offered (a brief refused for a lock, and the plan passes D2) → none (a start, a changed song, a changed plan text at the button).
