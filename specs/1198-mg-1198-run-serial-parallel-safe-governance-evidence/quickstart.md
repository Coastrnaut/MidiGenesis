# Quickstart: MG-1198

1. Build Release in your build tree through the build token.
2. Listing: `ctest --test-dir <build> -C Release --show-only=json-v1 > after.json`; compare names and RUN_SERIAL/RESOURCE_LOCK with the before listing (contract items 1-4).
3. Check: `ctest --test-dir <build> -C Release -R "^governance\.r8_serial_locks_b$"` prints `serial_locks_b: OK`.
4. Proof (test pool, `cmake -P cmake/build_token.cmake -DPOOL=test -- ...`):
   `ctest --test-dir <build> -C Release -R "<converted names>" --repeat until-fail:20 -j 24 --timeout 900`, then the neighbour set (`^(governance|evidence)\.` without serial or the locks) with the converted tests once at `-j 24`.
5. `ctest ... -R "^(governance|docs)\." -j 8`.
