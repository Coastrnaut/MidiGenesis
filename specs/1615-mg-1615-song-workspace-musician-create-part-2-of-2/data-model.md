# Data model: MG-1615

- **Proposed folder name**: at most `kMaxFolderChars` (80) code points and `kMaxFolderBytes` (128) bytes, valid UTF-8, no reserved character
  (`< > : " / \ | ? *`, control characters), not ending with space or period, not a reserved device name (else " song" added), never empty
  ("Untitled song"). Not stored by the rule.
- **Display title**: the song's title (1..256 bytes), stored in the workspace record; never derived from the folder.
