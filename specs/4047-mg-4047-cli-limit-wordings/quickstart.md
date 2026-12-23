# Quickstart: check MG-4047

Needs a Release build. No Claude account and no connection: the tests use the fake program in `tests/tools`.

1. `ctest --preset agent-ninja-release -R "^(core\.factory_run|core\.factory_interleave|cli\.factory_cli_route|test_claude_cli_stream)$"`: all pass.
2. By hand, with the fake program: plan a run of three cells, give consent and a usage reading, set `FAKE_CLAUDE_FIXTURE` to `tests/fixtures/claude_cli/limit_session.jsonl`, and start `factory run`. Expected: exit 4, code `factory.session_limit`, `cells/002` has no attempt, and the record of cell 1 has `limit.kind` `session`.
3. Start it again with `success.jsonl`: cells 2 and 3 are sent, cell 1 stays refused, the run ends as `incomplete`.
4. Planted fault: let `cliLimitFromText` know only "usage limit", "hit your limit" and "limit reached", build, and run step 1: the wordings test and the route test must fail.
