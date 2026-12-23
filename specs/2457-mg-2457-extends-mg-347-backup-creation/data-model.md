# Data Model: MG-2457 (test-side only)

- **SuggestionLinkage**: candidate id, task id, base version id, proposal id, proposal status, result content hash, result
  content bytes. Collected from every proposal, sorted by candidate id.
- **VersionIdentity**: version id, sequence, content hash. One per stored version, from each branch's full history,
  deduplicated.
- **TrackDigest**: branch name, then for each head track `track <id> <name>`, then `note <id> <start> <duration>
  <pitch> <velocity>` lines.
- **HeadSet**: branch name -> head version id and content hash.
- **NamedSet**: version name -> version id and content hash.

Validation: two workspaces are "the same song" when all five lists are equal, compared element by element. The first
differing element is printed.
