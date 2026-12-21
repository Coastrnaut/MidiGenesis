# Research: MG-1742

## R1 Reading the presets
- Decision: CMake `string(JSON)` in a `cmake -P` script.
- Rationale: CMake-only tooling rule; the presets file is plain JSON with no `include` of other files today (an
  `include` field would be reported as unsupported rather than silently ignored).
- Alternatives: `cmake --list-presets` (lists names only, no job counts); a C++ check in mg_repo_check (needs a build;
  rejected for a file read).

## R2 Planted negatives in the script
- Decision: build the two planted copies from the real text with `string(JSON ... REMOVE)` and `string(JSON ... SET)`.
- Rationale: no fixture file to drift from the real presets; the negatives always track the current file.
