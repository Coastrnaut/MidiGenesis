# Contract: window text when nothing was stored (MG-4998)

| Requests sent | Answers arrived | Window text |
|---|---|---|
| 0 | 0 | `Not created: <reason>` (unchanged) |
| 1 | 1 | `1 request was sent to the AI and may be charged. Its answer arrived but could not be stored: <reason>. Nothing is sent again by itself.` |
| N > 1 | ≥ 1 | `N requests were sent to the AI and may be charged. Their answers arrived but could not be stored: <reason>. Nothing is sent again by itself.` |
| 1 | 0 | `1 request was sent to the AI and may be charged. No answer could be stored: <reason>. Nothing is sent again by itself.` |
| N > 1 | 0 | `N requests were sent to the AI and may be charged. No answer could be stored: <reason>. Nothing is sent again by itself.` |

The model is asked exactly as before; the Create button behaves as before.
