# Quickstart: MG-1208

1. Build agent-ninja-release through the build token (configure first: new sources).
2. `ctest --preset agent-ninja-release -R "^(test_claude_cli_provider|test_provider_factory.*)$" --timeout 900` through the
   test token.
3. Expect: the fake single-turn request through the factory returns "Fake plan text for tests." and a record with
   backend cli; all 8 other entry points refused.
