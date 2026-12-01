# Research: MG-510 Candidate export

Full note: docs/round3/research/mg-510-candidate-export.md (sources S904, S905).

- **Decision**: a manifest lists every exported file once with size and SHA-256, plus the version identities.
  **Rationale**: BagIt defines a package as complete when every listed file exists and valid when every checksum verifies
  (S904). **Alternatives**: MIDI meta events only (not verifiable for WAV).
- **Decision**: publish files with a hard link from a complete temporary file. **Rationale**: a hard link creates a new
  directory entry for a file (S905), so publication fails instead of replacing an existing name; the file is complete
  before it becomes visible. **Alternatives**: check-then-write (race window), MoveFileEx without replace (Win32 in core).
  **Limitation**: hard links need the same volume and NTFS; a checked rename is the fallback with a small race window.
- **Decision**: WAV uses the built-in original oscillator renderer. **Rationale**: offline, no SoundFont or download.
  **Alternatives**: FluidSynth (optional, owner-approved elsewhere; not required for a preview export).
