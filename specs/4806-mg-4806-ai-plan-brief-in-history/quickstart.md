# Quickstart: MG-4806

Run: `ctest -R "^backlog\.mg_4806\."`

| Test | Shows |
|---|---|
| `listed_reused_deleted` | one entry with the exact brief before the request; reuse and delete in the History tab |
| `full_history_sends_nothing` | 5000 entries: 0 requests and the reason; after deleting one entry the request leaves |

Planted fault: `saveForDispatch` in `askForPlan` (today): both turn red.
