# MG-977 equivalence notes

## T002 gaps reported to the lead

Checked at the merge-base (main cac9854ca); line corrections are in amendments/001.md. No reclassification.

1. E52 fixtures-generate data-model difference: confirmed. The M2 data model lists `files[].name, group, sha256`; the
   emitter writes `files` as a count and `groups{name: {files, sha256}}`. Version 1: src/cli/studio_theory_fixtures.cpp:182
   (group `files` count), 183 (group `sha256`), 196 (top-level `files` count), 197 (`groups`). Version 2 has the same
   shape with the single group `v2`: 146-147, 155-156. No `files[]` array with `name`/`group` is written on either path.
   The converted test asserts the merged contract (the emitter shape); the data-model text needs the lead's fix.
2. E31 `album links`: confirmed absent. No `album links` command is registered under src/cli (the album commands are
   add-track, arc, check, create, duplicates, export, keys, motif-map, order, relations, repair, revision, sequence,
   token), and `rate_over_chance` / `contour_over_chance` occur nowhere under src/ or include/. The only reader is
   tools/evidence/entries/e31.cpp:211-221, whose comment already records "no such command in this build". The keys can
   only be planted (class P, "emitter absent"); the blocker path (not_estimable) is the real-shaped case.
