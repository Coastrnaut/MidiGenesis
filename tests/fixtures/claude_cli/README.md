# Claude Code CLI backend fixtures (MG-1205..1209)

Hand-written stream-json examples in the documented Claude Code shapes (research.md R4 of spec 1205; stream fixtures of MG-1207 cover each parse outcome). They contain no
real prompt, reply, account or credential data. They are replayed byte for byte by the fake claude executable
(tests/tools/fake_claude_cli.cpp); every result made from them is a mock and never evidence.
