# Contract: the next action of an uncertain recovered song (MG-4885)

## Core API (include/midigenesis/ai/factory.h, mg_core, Qt-free)

```text
// The kept reply files of an attempt folder: reply.txt, then reply-N.txt by N; only files that exist and can be read.
std::vector<std::string> keptReplyFiles(const std::filesystem::path& attemptDir);
// The next action of a song whose send may have left and whose outcome is not known, built from MG-4725's sentences.
std::string uncertainNextAction(int cell, const std::vector<std::string>& kept);
```

## Words (owner-pending defaults of MG-4725)

```text
uncertainNextAction(2, {"reply-1.txt","reply-2.txt"}) ==
  "The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. It was not sent again. "
  "Kept: reply-1.txt, reply-2.txt. This answer is incomplete. "
  "Check your account first, then: factory rerun --cell 2 (this can cost again)."
uncertainNextAction(2, {}) ==
  "The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. It was not sent again. "
  "Check your account first, then: factory rerun --cell 2 (this can cost again)."
```

## Callers

- recoverSending (factory_watch.cpp): every note that adopts no reply gets `next_action` and `kept_files` from these.
- cellStates (factory_run.cpp): a "sending" cell with no note and no live runner gets `next_action` from these.

## Unchanged

State, class, code, spend, events, record.json, the receipt checks and the adopted route of MG-1373. No new CLI command or MCP tool.
