# Quickstart: MG-1330

Build (token) `--target mg_core_tests mg_qt_tests`; run
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0044\.ac01_.*|test_cache_prefix_body|test_claude_messages|core\.provider_ops)$"`.
