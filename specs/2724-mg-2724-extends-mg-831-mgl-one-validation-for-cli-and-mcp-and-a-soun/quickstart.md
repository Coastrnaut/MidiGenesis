# Quickstart: MG-2724

    ctest --preset agent-ninja-release -R "^(backlog\.r8_451\.ac0[1-4]|core\.r6_adherence_planted|mcp\.r6_evaluate_adherence|backlog\.r8_359\.ac02|unit\.r6_mcp_validate_matches_cli|core\.mgl_guide_examples_lint)$"

Expected: the sounding and silent pickup songs report true and false; plans without PICKUP give today's report; the
engine and header hints match in CLI and MCP.
