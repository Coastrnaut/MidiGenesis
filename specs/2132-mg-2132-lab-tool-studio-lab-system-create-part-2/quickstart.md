# Quickstart: MG-2132

Build `mg_core_tests`; run `ctest --preset agent-ninja-release -R "^(backlog\.cap_0510b\.|catalog\.(discovery_lab|lab_))"`.

Result (2026-12-20, slot 6, Release Ninja build): 11/11 passed (backlog.cap_0510b.ac01_role_guarded_diverse_shortlist,
catalog.discovery_lab, catalog.discovery_lab_negative, catalog.lab_no_effect, catalog.lab_seed_sensitive,
catalog.lab_raw_semitones, catalog.lab_band_scope, catalog.lab_shortlist_classes(_planted), and the MG-2135/2136 tests);
"lab role-guard: 8 cycles checked, 3/3 planted reports refused, 0 problems".

Re-recorded fixtures (T008): report.json and report.md of c01, c03, c04, c05, c06 and c08 changed (c02 and c07 rewrote
byte-identical content). c03 and c08 gain drum_groove/drum_fill classes; c01, c03 and c06 gain dead zones; c04 and c05
drop an equal-valued second entry of one strategy. Every promoted candidate (c04-012, c05-000, c06-022, c07-006,
c08-012) stays rank 1 of its shortlist; promoted.json is unchanged. The c08 reject moved from -024 (no longer
shortlisted) to -027, the shortlisted euclid_drum_layers candidate, with a note in review.json.
