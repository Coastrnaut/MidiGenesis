# Research: MG-1115

## R1 Pin location
- Decision: constants in reproduce_track.h.
- Rationale: one reviewed place; a JSON pin file would be one more resource to move.
- Alternatives: tests/fixtures/pins-manifest.json (rejected: that file is pinned itself and not edited).

## R2 Reading the git object
- Decision: `git -C <root> show <commit>:<path>`, with `--rules-file` for planted roots.
- Rationale: offline and local; planted roots have no history.

## R3 Schema version
- Decision: v1 -> v2 because the `rules` object gains `commit`.
- Rationale: consumers that validate the shape see a new id instead of an unexpected key.

## R4 "Opens the path" detection
- Decision: the reader guard flags hits in C++/Python/CMake code where the path string reaches a file read
  (`fileSha256`, `readBytes`, `open(`, `file(READ`) and lists the rest as cite-only.
- Rationale: comments and rule strings are not reads.
