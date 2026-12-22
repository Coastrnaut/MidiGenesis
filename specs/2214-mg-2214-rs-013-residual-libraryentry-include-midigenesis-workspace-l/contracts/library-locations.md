# Contract: library facts per location (MG-2214)

Amends specs/334-mg-334-library-integration/contracts/library.md (additive; that folder is not edited).

- `LibraryEntry::locations` (C++), JSON key `locations` in each entry of `mg.workspace.library/1`, present only when
  non-empty. Each item: `{"branches": N, "headSequence": N, "interrupted": bool, "interruptedReason": "...",
  "lastCommit": "UTC"|null, "path": "...", "versions": N}`.
- Reader: absent = empty; present and not an array, or an item without integer counts or a string path = `ws.library.schema`
  (loadLibrary reports `ws.library.corrupt`).
- `midigenesis_ws library list` text: after `    copy: <path>` add `  versions N, branches M` and `, interrupted: <reason>`
  when interrupted, for entries with records; other entries print as before. `--json` carries `locations` as written.
