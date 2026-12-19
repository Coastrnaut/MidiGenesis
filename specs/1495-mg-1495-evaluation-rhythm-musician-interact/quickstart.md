# Quickstart: MG-1495

Build `mg_core_tests` through the build token, then:

`ctest --preset agent-ninja-release -R "^backlog\.cap_0162\.ac01_audition_shifted_accent_grid$"` — expects `accent_audition_check: OK`.

The planted song accents beat 1 (velocity 120, other sixteenths 60). Shift 4 puts 120 on beat 2; the song's notes and
its SMF bytes are unchanged; the audio peak is above -40 dBFS and differs from the unshifted render.
