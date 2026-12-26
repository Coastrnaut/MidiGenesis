# Data model: MG-4734

| Item | Where | Meaning | Rule |
|---|---|---|---|
| picked server | detection options | `http://127.0.0.1:<port>/v1`, or empty | empty: first look, no key read; set: only this address is asked; any other form is refused with nothing sent |
| key needed | detection result | addresses that answered 401 or 403, in the order asked | addresses only, never a key |
| named server | AI settings page, in memory | the address the button picks | set only when a key is stored for it; cleared when a look starts, when an offer is found and when the connection is removed |

Page states: no offer (button off) -> key needed, key stored (button on) -> press -> look with the key -> offer (button uses the model), or key
needed again (button on, nothing repeats by itself).
