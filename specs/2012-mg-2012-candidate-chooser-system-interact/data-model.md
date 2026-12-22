# Data model

- **DiverseArchiveOptions**: threshold (0..1, default 0.8), unitSteps (4).
- **ArchiveMember**: recordHash, branch, revision, contentHash.
- **LeftOut**: recordHash, reason (`similar` | `not_draft` | `content`), like (kept record hash), similarity.
- **DiverseArchive**: members, leftOut, similarity (members x members; 1 when neither has a fingerprint, 0 when only one has none), threshold.
