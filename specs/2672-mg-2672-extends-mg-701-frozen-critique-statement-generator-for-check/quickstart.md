# Quickstart: MG-2672

`ctest --preset agent-ninja-release -R "^backlog\.r8_399\.ac01$|^core\.durable_critique|^core\.agent_findings$" -j 8 --timeout 900`
Expected `mg2672_unlocated_critique_check: OK`; the durable-critique and agent-findings tests unchanged.
