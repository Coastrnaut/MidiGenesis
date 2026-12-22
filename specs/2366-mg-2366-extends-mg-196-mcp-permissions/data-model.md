# Data Model: MG-2366

## Resource entry (fixed)
- uri, name, title, description, mimeType, text (unchanged)
- capability: exactly one of the default read grants; for the four fixed resources `catalog.read`

## Resource template (project summary)
- uriTemplate `midigenesis://session/{session_id}/project/{project_id}/summary`
- capability: `score.read` (also required inside the session restriction at read time)

## Rules
- Offered(entry, policy) = policy grants entry.capability
- Readable(uri, policy, session) = uri is an offered fixed entry, or an opened project's summary in a session where the
  template is offered and the restriction (if any) contains `score.read`
- Invariant: for every policy, the readable fixed URIs equal the listed URIs
