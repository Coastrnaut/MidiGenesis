# Quickstart: MG-1207

1. Build: agent-ninja-release through the build token (CLAUDE.md slot rules).
2. Run: `ctest --preset agent-ninja-release -R "^test_claude_cli_stream$" --timeout 900` through the test token.
3. Expect: every fixture parses to its code; success fixture gives text "Fake plan text for tests.", usage 120/8,
   cost estimate 0.0012, CLI version 0.0.0-fake.
