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

## T023 E31 B = C: gap reported to the lead (for research)

The spec clarification asks what the converted test asserts for the plan wording "arms B and C identical give
not_estimable", which no old assertion covers. The merged MG-937 contract (tools/evidence/entries/e31.cpp: the B-C
secondary at the `secondaries` loop over `{"B-C", "A-C", "A-B.contour"}`, and `b_c_by_construction` true in
`secondary`) defines no not_estimable record for B = C: when the arm-B and arm-C link values are equal, the B-C row is an
ordinary paired record (Hodges-Lehmann estimate 0, its raw p, n_units over the unrelated albums), and the
`b_c_by_construction` label is always written. So, as the task says, the new check E31-BC in tests/r6/e31/test_e31.cpp
asserts the contract as merged on a support run whose arm-C `album links` replies are made byte-equal to the arm-B reply
of the same album and seed (class P, planted): outcome support, a B-C row with estimate 0 over 15 albums and a raw p,
`b_c_by_construction` true, no not_estimable record. No behaviour was invented. Gap for research through the lead: if
the plan means B = C to give a not_estimable B-C secondary, the E31 contract needs that record first (a new MG id; not
in this group's files).
