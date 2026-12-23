# Contract: song consent after an assistant merge and a reopen

| Step | Consent store bytes | mock grant | replay grant |
|---|---|---|---|
| recorded | B0 | G1 | G2 |
| after song.merge (apply) under the grant | B0 | G1 | G2 |
| after reopen | B0 | G1 | G2 |
| after song.promote (apply) and reopen (second fixture) | B0' | G1' | G2' (as recorded on that fixture) |
| song never given consent, after merge and reopen | absent | none | none |

The MCP tool list (with and without the grant) contains no tool name with "consent"; song.merge with an extra "consent"
field is refused, nothing written.
