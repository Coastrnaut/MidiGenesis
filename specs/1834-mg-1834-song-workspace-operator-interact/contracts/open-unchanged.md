# Contract: open unchanged or refuse (MG-1834)

- Older format (1..current-1), writable open: migrated (MG-352 safety copy first); for every version: same content
  hash, score hash and default SMF bytes as when written.
- Newer format: refused writable and read-only with `ws.schema.newer`; the file is unchanged.
- Classic .mgproj imported (MG-333): one version whose notes and SMF bytes equal the project as read.
- Portable archive imported under another root: every version's content and score hash and every branch head's SMF
  bytes equal the source; an archive whose song data was altered is refused (ws.archive.*) and leaves no target folder.
