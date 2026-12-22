# Contract: `Result<DiverseArchive> chooseDiverseArchive(ws::WorkspaceService&, const std::vector<std::string>& recordHashes, const DiverseArchiveOptions& = {})`

- Errors: `archive.options` (threshold outside 0..1 or not a number), every `loadCandidate` error.
- Keeps candidate i when its branch opens as a draft at the candidate revision with the record's content hash, and its
  similarity to every kept member is below the threshold (unknown similarity: both without fingerprint counts as equal).
- Reads only; deterministic.
