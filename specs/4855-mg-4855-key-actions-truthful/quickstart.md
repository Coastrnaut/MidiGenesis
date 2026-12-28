# Quickstart: MG-4855

From the work copy's root, after building `mg_qt_tests`, `mg_studio_tests` and `key_custody_recovery_check`, on a base with MG-4831:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_claude_connect|test_ai_account|test_connect_claude_dialog|test_mg4379_.*|test_mg4281_.*|test_mg4286_.*|test_mg4823_.*|backlog.mg_(4060|4281|4286|4379|4741|4823)\..*|backlog.cap_0014.*)$"
```

Expected: all pass. No test needs a stored key or a network. Texts: [the contract](contracts/key-texts.md).
