# Quickstart: MG-1496

Build `mg_core_tests` through the build token, then:

`ctest --preset agent-ninja-release -R "^(backlog\.cap_0162\.ac02_infill_honours_controls|core\.regen.*)$"`

Expected: `infill_controls_check: OK`; the toy engine writes chords at pitches 40..96 on every sixteenth; with a range
60..71 every new note is inside; with density 3, busyness 0.25 and polyphony 1 every regenerated bar meets them; without
controls the event hash equals the run without the option; invalid values are refused with `regen.bad_controls`.
