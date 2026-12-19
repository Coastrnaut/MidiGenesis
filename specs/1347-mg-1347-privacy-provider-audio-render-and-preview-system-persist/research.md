# Research: MG-1347

## R1 Trusting a remembered fingerprint

- Decision: trust the remembered fingerprint only if path, size, modification time, creation time and metadata-change
  time match and it was taken at least 2 s after the file's modification time; otherwise read the file again.
- Rationale: the same "racily clean" rule Git uses for its index. A rewrite within one timestamp tick of the last
  fingerprint always forces a re-read; a copied or renamed-in file has its own creation time on Windows, and on Linux
  and macOS any write or rename changes the metadata-change time.
- Alternatives considered: re-hash on every resolution (correct but reads a SoundFont of hundreds of MB at each preview);
  key on size and modification time only (the present defect); add a content sample hash (still misses swaps outside the
  sample).

## R2 Safety window

- Decision: 2 seconds.
- Rationale: FAT and some network shares store modification time at 2 s granularity; NTFS, ext4 and APFS are finer.

## R3 Making the swap deterministic in the check

- Decision: write same-size different content and restore the exact old modification time with
  `QFile::setFileTime(..., FileModificationTime)`; each repetition writes a fresh file so its fingerprint is inside the
  window.
- Rationale: reproduces the worst case (size and modification time preserved) without depending on timer resolution.

## R4 Observing re-reads

- Decision: a process-wide count of full fingerprint reads, read-only, declared in the loader header.
- Rationale: SC-003 needs an observable figure; the count has no behaviour attached.
