# Quickstart: MG-4060

Build the test programs `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests`, then run:

```
ctest --preset agent-ninja-release -R "^(backlog\.mg_4060\..*|backlog\.cap_0014\.ac02.*)$"
```

Expected: every test passes. Each `backlog.mg_4060` test walks the 16 values of `tests/support/wrong_claude_keys.h`.

By hand in the studio: open AI settings, paste `platform.claude.com/settings/keys`, press Replace. The page says that the key
was not stored because it is a web address, and the state line still says that a key is stored.

Planted fault: let `validateClaudeKey` skip the web address and provider rules. The four route tests and the read test fail.
