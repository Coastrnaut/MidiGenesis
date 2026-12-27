# Quickstart: MG-2395

1. Build `mg_core_tests` and the CLI through the build token.
2. `ctest -R "^backlog\.r8_122\.ac0[1-3]$"` -> 3 pass.
3. `ctest -R "^(cli\.analyze|core\.musicxml_|export\.musicxml_xsd|backlog\.cap_0144\.|backlog\.cap_0166\.)"` -> green (byte-identity).
4. Each `MG2395_PLANT=acNN` build fails its case. ac04 is not built.
