# Quickstart: MG-3809

1. `midigenesis mgl examples --out reference.md` writes the corrected reference.
2. Save one of its examples and run `midigenesis mgl validate --lint FILE`: no finding.
3. `ctest --preset agent-ninja-release -R "^mgl\.served_guide_examples_lint_clean$"` checks the command, the MCP guide and the prompt.

## Results

Filled in at the end of the implementation.
