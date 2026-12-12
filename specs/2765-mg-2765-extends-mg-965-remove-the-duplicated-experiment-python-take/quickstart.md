# Quickstart: MG-2765

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_492\.ac01$"` (through the test token) prints
   `mg965 wording note: OK (4 facts, 5 planted rejected)`.
2. Planted check by hand: run the driver with `-DNOTE=` a copy lacking `fa57165b3`; it ends `FAILED` naming
   `MISSING F2 in note`.
