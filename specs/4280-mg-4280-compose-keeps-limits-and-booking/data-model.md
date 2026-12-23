# Data model: MG-4280

## BudgetSession (in memory, one per way and window)

| Field | Meaning |
|---|---|
| turn | lock: one Compose plans at a time |
| used | the budget ledger of all earlier Compose requests of this way: counts, tokens, cost, codes |

- Starts empty with the window, is never reset and never saved.
- Rule: read and written only while `turn` is held.

## Entry in the song's cost record (existing, MG-485 and MG-833; no new field)

| Field | Value for Compose |
|---|---|
| period | the window's period, `studio <UTC start>Z` |
| role | `generate_compose` |
| provider profile | `claude` or `local_compatible` |
| model, worst-case tokens and cost, reported tokens and cost, state, failure code | as for the other studio requests |

States: reserved → dispatched (before the request leaves) → completed, failed sent, failed unsent; an entry left open by a
crash becomes uncertain when the song is opened again.
