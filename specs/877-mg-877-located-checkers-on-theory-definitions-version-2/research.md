# Research: definitions version 2 checkers

- Decision: version option, default 1. Rationale: byte identity of version 1 (FR-003) and no caller change.
  Alternative: new rule ids per version, rejected (the definitions keep the ids; findings carry definitions_sha256).
- Decision: reuse the MG-875 reference (already version 2) as the independent oracle. Rationale: clean-room reading of
  the same file; agreement is the validity evidence. Alternative: write a new reference, rejected (duplicate effort).
- Decision: performed input only by declaration. Rationale: a timing heuristic would itself need validation.
- Decision: hold the cadence part on the seam deviation. Rationale: tests/r6/seams/seam_contract_frozen.cmake lists
  checkers_harmony.cpp/.h; MG-760/766 started, so the deviation needs owner approval (red-team M8).
- Decision: V7 melody-pair results apart. Rationale: V7 says "kept apart from chorale results".
