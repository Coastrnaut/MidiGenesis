# Quickstart: check the resume of a batch

Build `mg_studio_tests` with the agent preset, then run:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0044\."
```

| Test | Shows |
|---|---|
| `backlog.cap_0044.ac10_batch_resumes_without_resend` | a batch sent in one window is open, counted and collected in the next one; one submission in total |
| `backlog.cap_0044.ac11_saved_only_batch_is_uncertain` | a saved record is uncertain, counted once and never sent; a damaged one is named |

## Fail checks

Plant each fault, build, run, and put the code back:

1. The window does not read the records of the song: `ac10` fails.
2. Resuming a submitted record submits it again: `ac10` fails (two submissions).
3. Resuming a saved record submits it: `ac11` fails (a connection).
