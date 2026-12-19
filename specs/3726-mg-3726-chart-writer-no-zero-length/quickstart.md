# Quickstart

1. Build mg_core_tests and midigenesis through the build token.
2. `ctest --preset agent-ninja-release -R "^(mgl\.chart_zero_length_diagnostic|core\.chart_empty_take)$"`.
3. Census: export each v1 400 chart with the branch binary into MidiGenesis-tmp and count same-tick note pairs (counts
   only, in the combined §9 rerun record).
