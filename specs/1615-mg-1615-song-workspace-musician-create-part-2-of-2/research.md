# Research: MG-1615

- Decision: 128-byte cap. Rationale: ext4, XFS and APFS allow 255 bytes per name, NTFS 255 UTF-16 units; 128 bytes plus " song" or " 99"
  fits all of them, and equals `kMaxTitleBytes`, so every quick-start title keeps its folder. Alternatives: 255 (rejected: no room for the
  suffixes, and APFS counts the decomposed form); per-platform caps (rejected: a platform seam for no gain).
- Decision: keep names as given (no normalisation). Rationale: macOS file systems look names up in either form; normalising would change
  Windows results. Alternative: NFC everywhere (rejected).
- Decision: a new acceptance check that creates the folders on the real file system of the CI platform. Rationale: the AC is about creation
  on every platform; the pure table in composer_quickstart_check cannot show it.
