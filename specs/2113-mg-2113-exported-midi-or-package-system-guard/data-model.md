# Data Model: MG-2113

- export_hash_v<N>.tsv: `route<TAB>input<TAB>seed<TAB>bytes<TAB>sha256`, one row each, sorted; never edited in place.
- Measure finding (string): "part <id> measure <n>: length <x> divisions, <b>/<t> needs <y>".
- Document.holdAcrossSections: bool, default false; MGL `HOLD ACROSS SECTIONS`; JSON `"hold": "across_sections"` (absent = false).
- ArchiveRequest.reproducible: bool, default false (workspace command); studio true.
- BundleListing: files (relative path, sha256) sorted by path; leftOut (path, reason).
