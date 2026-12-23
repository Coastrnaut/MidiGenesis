# Quickstart: MG-4110

Build `mg_studio_tests` (agent-ninja-release), then
`ctest --preset agent-ninja-release -R "^test_unchosen_network_mode$"`.
Expected: fresh file shows both notes; picking the shown Offline stores it and the next Claude Code send is refused
`net.offline` with no program started, also after a restart; adding and removing a host and a LAN server stores no mode.
Each planted fault (plan.md) set as an environment variable makes at least one case fail.
