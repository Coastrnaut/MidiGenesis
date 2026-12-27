# Quickstart: The consent says where answers are stored (MG-4398)

No real Claude Code and no network.

```powershell
ctest --preset agent-ninja-release -R "^(test_verb_reply_kept|test_claude_cli_studio_route)$"
```

Expected: both pass. The planted faults: `planted-4398-sentence-missing.patch` (the text without the sentence) and
`planted-4398-answers-in-song-folder.patch` (the song also stores the whole answer, words around the chart included); each fails exactly the rows about it.
