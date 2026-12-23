# Quickstart: MG-4119

Prerequisites: a Release build of the agent-ninja preset; fakes only, never the real Claude Code.

1. Reader: `ctest --preset agent-ninja-release -R "^test_claude_cli_stream$"`; the safety-stop cases pass, a real other
   model is still `cli.model_swap`.
2. Factory: `ctest --preset agent-ninja-release -R "^core\.factory_run$"`; a three-cell run with a stopped middle cell
   sends cells 1 and 3, does not stop, holds cell 2 as `safety_stop` with the plain next step.
3. CLI: `ctest --preset agent-ninja-release -R "^cli\.factory_cli_route$"`; `factory rerun --cell 2` exits refused with
   `factory.safety_stop_unchanged` and zero sends; an old `cli.model_swap` record with a stopped stream is refused and
   named by `factory status`; its record bytes are unchanged; `factory post` refuses with `factory.reply_incomplete`.
4. Studio: `ctest --preset agent-ninja-release -R "^test_ai_verbs_gui$"` (offscreen); after a safety stop the send
   control is disabled.
5. Planted: put the safety rule after the unknown-error rule, or count the retry line as a continuation; a test fails.
