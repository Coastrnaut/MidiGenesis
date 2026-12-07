# Quickstart: MG-985

From the slot root, through the build token (CLAUDE.md wrapper):

1. Build `agent-ninja-release`.
2. `ctest --preset agent-ninja-release -R "^(core\.r7_linux_build_part2|core\.r7_note_identity)$" --timeout 900`
   -> both pass; the note identity log shows 40 `ok` lines and the planted case caught.
3. `ctest --preset agent-ninja-release -R "^(core\.r7_linux_build_part1|governance\.r6_pin_manifest)$"` -> pass
   (MG-984's pins unchanged; manifest counts match).
4. `git diff <pin revision> -- src/generators src/analysis src/evolution src/composer include/midigenesis` shows only
   added `#include` lines.

Linux: not run here; the Linux CI job (MG-993) runs the same two tests. Until then Linux results are unverified.
