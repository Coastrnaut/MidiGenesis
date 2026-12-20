# Quickstart: MG-1807

Build `mg_evidence` (token wrapper, `--target mg_evidence`), then
`ctest --preset agent-ninja-release -R "^backlog\.cap_0310\.ac01_"`; expected `backup check: OK`.
The test plants every exclusion class as stand-ins in the build folder; nothing real is read.
