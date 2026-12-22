# Research: MG-3924

- Decision: use the bundle export's own test switches (failAfterFile, failAfterSwap). Rationale: they fail the real replace at each
  step; MG-1041's bundle-safety tests use them. Alternative: kill a process (covered by MG-1041 kill cases).
- Decision: decide "Song" by trying it and asking whether it is the same folder as "song". Rationale: the volume, not the platform,
  decides case; NTFS folders can be case-sensitive. Alternative: skip on Windows (rejected: misses case-sensitive folders).
- Decision: clip folders through clipPreview (writes nothing). Rationale: it prints each clip's folder and runs the same refusal as
  the export. Alternative: a full production export (slower, same result).
