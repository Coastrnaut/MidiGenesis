# Claude Code CLI backend fixtures (MG-1205..1209)

What this is: hand-written Claude Code stream examples replayed by the fake claude program in tests.
How to run it: nothing to run here; the Claude Code backend tests replay them (run with `ctest --preset
windows-msvc-release`).

Hand-written stream-json examples in the documented Claude Code shapes (research.md R4 of spec 1205; stream fixtures of MG-1207 cover each parse outcome). They contain no
real prompt, reply, account or credential data. They are replayed byte for byte by the fake claude executable
(tests/tools/fake_claude_cli.cpp); every result made from them is a mock and never evidence.

`factory_two_turns.jsonl` (MG-3656): a reply in two assistant text turns, for the factory's flag-and-join rule.
`factory_truncated.jsonl`, `factory_truncated_empty.jsonl` (MG-3912): a reply cut off at the output limit (stop reason
`max_tokens`), with and without text. `factory_truncated_continued.jsonl`: cut off in the first turn, finished in the second.
`factory_refusal.jsonl` (MG-3668): a reply that ends with stop reason `refusal` (a model-side safeguard refusal).
