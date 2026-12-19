# Quickstart: MG-1486

Build `mg_core_tests` through the build token, then:

`ctest --preset agent-ninja-release -R "^core\.analysis\.playability_profile$"` — expects `playability_profile_check: OK`.

The planted song (see the test header) checks: flute two-note chord and a held note (polyphony, located), violin three
notes (limit 2), piano C2/C4/C6 (3 hands) and a two-hand chord (no finding), drums skipped, touching notes not sounding.
