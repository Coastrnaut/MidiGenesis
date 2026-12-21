# Quickstart: MG-3487

1. Build `mg_core_tests`, `mg_qt_tests`, `midigenesis` and `midigenesis_ws` with the agent preset.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3487\."`: all pass.
3. Compile a plan in A minor without HARMONY and with `TRACK A { ENGINE arp_up; ROLE ARPEGGIO }`: the MIDI file holds only
   A, C and E. With `--sound-rules 1` it holds A, C sharp and E.
