# Quickstart: MG-4103

Build `mg_studio_tests` and the core check through the build token; run
`ctest --preset agent-ninja-release -R "^backlog\.mg4103\." --output-on-failure`.
Expected: ac01 (2 stored before the 3rd request, 2 listed, 3 requests), ac02 (reopen: 2 listed, 0 requests, interrupted
named), ac03 (2 requests, the first kept, the second listed and stored by
the next save, reason shown), core hook check OK. Plant `MG_PLANT_MG4103` (scratch patch): ac01 and ac02
fail. Neighbours: test_composer_session, the MG-611 durable loop tests.
