# Quickstart: MG-1254

1. Check `build-tokens/QUIET` is absent; build `agent-ninja-release` through the build token.
2. `ctest --preset agent-ninja-release -R "^ai\.grammar_decoding$"` -> prints `grammar_decoding_check: OK`.
3. Unchanged-bytes evidence: `ctest -R "request_body|prompt_kit_plan|api_thinking_roundtrip"` pass unchanged.
Expected: AC-1 record on + grammar equals export; AC-2 digest equal with option off; AC-3 unsupported announced, same backend.
