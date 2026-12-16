# Specification analysis (speckit-analyze), 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Coverage | MEDIUM | FR-003, FR-004, T005 | Old plans in the repository that move by semitones get the new warning; a recorded list of warnings or a test that expects none could change | T005 first lists these plans; each one is named in the code commit, none is loosened |
| A2 | Consistency | LOW | plan, MG-1404 | MG-1404 lets a plan name a scale apart from its key; scale steps then count in that scale | Covered by T003 with the scale of the plan; its case belongs to MG-1404 |

Coverage: FR-001 T001 T002 T003; FR-002 T002 T003; FR-003 T004 T005; FR-004 T007; FR-005 T001 T002 T006. SC-001 T002; SC-002 T007.
Requirements 5, tasks 9, coverage 100%. Constitution: no conflict. Critical issues: 0.

## Coverage of every MUST, 2026-12-13

Tests: mgl.motif.diatonic_transpose (A), mgl.motif.out_of_key_named (B). Written, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 a theme moves by scale steps, up, down and by 0 | A: C5 E5 G5 in C major with 1, -1, 0 and 7; other keys; no KEY |
| FR-001 a theme used in a phrase moves | A: PHRASE M { A; A DIATONIC 2 } |
| FR-001 other values are refused with the reason | A: 128, -128, X and a note above G9, by code |
| FR-002 lengths and rests stay | A: C5 R G5 with 1/4 1/8 3/8 |
| FR-003 one warning at the statement names the notes and the theme | B: path and full text; two tracks with the theme give one |
| FR-003 the same for a phrase | B: path /phrases/0/items/1/transforms/0 |
| FR-003 only notes that were in the key, and all keys of the plan count | B: F#5 that was outside before; MODULATE G_MAJOR |
| FR-003 the song is made with the same notes | B: 74 78 81 |
| FR-004 older plans keep notes and hash | core.mgl_theme_follow, core.mgl_directives and core.mgl_modulate_key compare older plans with fixed hashes |
| FR-005 text form and JSON form keep the move | A: last block |
| SC-001, SC-002 | as FR-001 and FR-004 |

nothing missing. Open: T007 (record of grammar revision 4).

Plans of the repository that now get the warning mgl.motif.out_of_key (found with `midigenesis mgl validate`, once each; their notes do not
change): docs/lab/ep-pilot/04_first_light.mgl, tests/fixtures/album/04_first_light.mgl, tests/fixtures/mgl/lint/p0/final_04_first_light.mgl,
tests/fixtures/mgl/lint/p0/r1_04_first_light.mgl and tests/fixtures/orchestration/state_project.mgl. The other 29 plans with TRANSPOSE get none.
The 15 plans in text form of tests/r6/mgl/versions-v2 compile to MIDI files with the recorded hashes (checked with the command line tool by hand;
no test was run).

Diagnostic registry regenerated 2026-12-14 (resources/mgl/diagnostics.json, 226 to 233 codes; its sha256 in resources/MANIFEST.json). Written with
`midigenesis_ws studio mgl diagnostics --list/--explain`, which reads the same registry function as the documented tool
`mg_core_tests r6_mgl_diag_registry_fresh --write`; that tool is a test program and no test program is run in this build. 223 of the 226 older
entries are byte-equal. New: mgl.compile.drum_map, mgl.compile.max_leap, mgl.compile.upbeat_silent, mgl.compile.voicing_heard, mgl.motif.out_of_key,
mgl.motif.upbeat, mgl.tx.voicing_region. Changed:
- rule of mgl.arr.duplicate_override: "arrangement checks" to "override_controller", because the grammar now names the code in the new production
  of `IN S { CC ... }` (the rule is the first production that names a code).
- rule of mgl.sem.contradiction: "semantic checks" to "section_item", for the same reason (the section items name it since MG-1404).
- example and message of lint.directive.no_effect: its seed plan with VOICING now says "no ENGINE track that plays chords uses the harmony"
  instead of "engines voice the chords", because VOICING is heard since MG-1518.
To be checked by governance.r6_mgl_diag_registry_fresh in the final test run.
