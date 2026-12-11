# Contract: free-text redaction, glued keys (MG-1031b)

`redactPatterns(text, report)` (MG-1031 contract) additionally replaces each glued key of data-model.md with `[secret]`,
keeps every byte before and after it, and adds one to `report.secrets` per key. Masking profiles (`redactKey`,
`redactSecrets`) are unchanged.
