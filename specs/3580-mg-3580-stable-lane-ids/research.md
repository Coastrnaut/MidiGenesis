# Research: MG-3580

**Where the ID lives.** Decision: the existing `Track::id` (MG-829 fills missing and repeated ones on import). Rationale: locks already match by it; a second ID would drift. Alternative: a new lane key string; rejected, no gain.

**How a caller gives the ID.** Decision: `id:<n>` in the existing text field. Rationale: the input schemas are part of the shared MCP catalogue, which only the integration lane edits (BUILD-1000 rule 10). Alternative: a new `track_id` integer field; better long term, sent to the lead as a follow-up.

**Ambiguity.** Decision: refuse and list the IDs. Codex d40c4f92a: "Require ID selection or reject ambiguity." Alternative: take the first match and warn; rejected, an assistant does not always read warnings.

**Lock text.** Decision: add the ID only where the name does not identify the lane. Rationale: the MG-3558 contract and its tests keep their exact wording for unique names. Alternative: always add the ID; rejected for now as it changes every refusal text.
