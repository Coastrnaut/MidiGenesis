# Quickstart: MG-1058 (after the E41 window closes)
1. Build through the token.
2. `ctest --preset agent-ninja-release -R "^core\.r6_metric_(relation_declarations|validity|cards)"`.
3. Regenerate docs with the check's `--write <root>` and the card writer; commit; run `^(governance|docs)\.`.
4. Composite parity: `ctest --preset agent-ninja-release -R "composite"`.
