# Data Model: A network mode that was not chosen is not shown as Offline (MG-4436)

Nothing new is stored. What the list shows follows from what is stored:

| Stored | The list shows | Claude Code | Other providers |
|---|---|---|---|
| no mode | "Not chosen yet" | works, with its consent and its send window | offline |
| offline, local, remote | the mode | as the mode says | as the mode says |
| a mode that cannot be read (MG-4379) | Offline (no network) | held back | offline |

One way only: a pick leads from "Not chosen yet" to a mode, never back.
