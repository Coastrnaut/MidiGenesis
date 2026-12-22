# Quickstart: MG-2113

Build Release (agent preset), then per part:
`ctest --preset agent-ninja-release -R "^backlog\.cap_0498\.ac0[1-5]_"`. Part a also runs on the Linux and macOS CI jobs.
Exported files go to the test's own temp folder; nothing is committed except the hash table.
