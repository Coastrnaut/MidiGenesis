# Research: MG-2366

## D1. Where the gating capability lives
- Decision: a `capability` field on each resource entry, plus a named constant for the template's capability.
- Rationale: one source for list and read (FR-004), so they cannot drift; a test can walk the table.
- Alternatives: keep the hard-coded checks in the read path and filter the list separately (rejected: two sources).

## D2. Keeping existing callers and goldens
- Decision: `resourceListJson(const PermissionPolicy&)` and `resourceTemplateListJson(const PermissionPolicy&)`; the
  no-argument forms remain and use the default policy.
- Rationale: other callers (catalogue dumps, interface index, tests) keep the full default list; the default policy
  grants both read capabilities, so the output is the same bytes (FR-005).
- Alternatives: change every caller (rejected: wider diff in other slots' files).

## D3. How the planted fault is made
- Decision: the check program has a `planted` mode that builds the MG-196 reply (the unfiltered list) and runs the same
  assertions; it must report a failure, and the test passes only when the real list passes and the planted list fails.
- Rationale: proves the test can tell the reverted behaviour apart without shipping a fault switch in the product.

## D4. Refusal shape
- Decision: unchanged (clarification 1): not-available with reason `mcp.permission.denied` for an existing resource
  that is not offered; plain not-found for an unknown URI.
