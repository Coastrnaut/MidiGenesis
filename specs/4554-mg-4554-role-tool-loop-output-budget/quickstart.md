# Quickstart: check MG-4554 (offline)

1. `ctest --preset windows-msvc-release -R "^(core\.role_tool_use|backlog\.mg_4554\.)"`.
2. Expected: with 40 tokens left no request offers tools and no reply is cut off; the existing rows pass unchanged.
