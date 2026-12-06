# Data model: MG-776

- sealed.sha256: lines `<sha256>  <relative path>` sorted by path, final `set <sha256>` = sha256 of the file lines
  joined with LF (R6-245).
- unseal.json (`midigenesis.r6.holdout_unseal.v1`): files (72), set_sha256, evidence_source_commit,
  evidence_build_sha256, songs_checked, excluded [{file, code}], users, tool.
- States: sealed (only sealed.sha256) -> unsealed (72 files + unseal.json, committed after the evidence build).
