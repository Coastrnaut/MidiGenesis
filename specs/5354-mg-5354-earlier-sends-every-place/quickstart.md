# Quickstart: Earlier sends from every place

1. Build the Release preset.
2. `ctest -R "mg_5354|private\.|mg_5228|mg_5284|api_verb_route"`. Expected: all pass. No test sends anything; Claude Code is the fake program, the Claude API a scripted stand-in.
3. By hand, with a stand-in only: ask the AI panel for a change, open Edit > Private parts. The notice names the call. Rename `calls.jsonl` of that song to a folder of the same name: the notice says that the record of Claude Code calls can't
   be read.

Texts: [contracts/notice.md](contracts/notice.md).
