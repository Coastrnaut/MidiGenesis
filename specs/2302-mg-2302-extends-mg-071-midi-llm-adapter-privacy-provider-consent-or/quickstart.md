# Quickstart: MG-2302

1. Build `--target mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_029\.ac01|unit\.ai)$"` through the test token (the existing MG-066 unit
   test must still pass). Expected: `planted fault (MG-071 record without the mark): caught` and
   `mg2302_mock_phrase_record_check: OK`.
