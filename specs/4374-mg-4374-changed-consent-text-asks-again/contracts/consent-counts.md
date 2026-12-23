# Contract: when a stored consent for Claude Code counts

| Stored entry | Window at **Send** | Send without the window |
|---|---|---|
| none | asks | `consent.required` |
| withdrawn | asks | `consent.required` |
| another version number or model | asks | `consent.required` |
| fingerprint of another text | **asks** | **`consent.required`** |
| fingerprint missing or damaged | **asks** | **`consent.required`** |
| fits | does not ask | goes on to the other checks |

The question shows the whole text of today. **Do not allow** gives `consent.required`, starts nothing and changes no entry.
