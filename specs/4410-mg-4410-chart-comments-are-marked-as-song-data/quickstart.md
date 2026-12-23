# Quickstart: The AI is told that song text is not an instruction (MG-4410)

Stand-ins only. No provider is contacted.

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.mg_4410\..*|core\.ai_verbs|test_ai_verbs_gui|test_api_verb_route)$"
```

Expected: all pass. The tests of part 2 exist only after the owner's yes.

| Patch | Part | Fails |
|---|---|---|
| `planted-4410-no-note.patch` | 1 | `backlog.mg_4410.note_counts_comments` |
| `planted-4410-reply-comments-kept.patch` (today's way) | 1 | `backlog.mg_4410.global_change_keeps_comments` |
| `planted-4410-sentence-missing-in-one.patch` | 2 | `backlog.mg_4410.sentence_in_all_three` |
| `planted-4410-comment-left-in-on-one-connection.patch` | 2 | `backlog.mg_4410.no_comment_in_any_request` |
| `planted-4410-global-change-sends-comments.patch` | 2 | `backlog.mg_4410.no_comment_in_any_request` |
