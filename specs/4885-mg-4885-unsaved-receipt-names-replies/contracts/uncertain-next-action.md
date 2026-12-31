# Contract: the next action of an uncertain recovered song (MG-4885)

## Core API (include/midigenesis/ai/factory.h, mg_core, Qt-free)

```text
// The kept reply files of an attempt folder: reply.txt, then reply-N.txt by N; only files that exist and can be read.
std::vector<std::string> keptReplyFiles(const std::filesystem::path& attemptDir);
// The next action of a song whose send may have left and whose outcome is not known, built from MG-4725's sentences.
// unmatched: a receipt is on disk and was refused (MG-1373 FR-004); the kept files are named but not offered as this song's.
std::string uncertainNextAction(int cell, const std::vector<std::string>& kept, bool unmatched = false);
```

## Words (owner-pending defaults of MG-4725)

```text
uncertainNextAction(2, {"reply-1.txt","reply-2.txt"}) ==
  "The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. It was not sent again. "
  "Kept: reply-1.txt, reply-2.txt. This answer may be incomplete. "
  "Check your account first, then: factory rerun --cell 2. Sending this song again is a new request and uses allowance again."
uncertainNextAction(2, {}) ==
  "The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. It was not sent again. "
  "Check your account first, then: factory rerun --cell 2. Sending this song again is a new request and uses allowance again."
```

```text
uncertainNextAction(1, {"reply.txt"}, true) ==
  "<common sentence> Kept: reply.txt. It could not be matched to this request, so it is not used. "
  "Check your account first, then: factory rerun --cell 1. Sending this song again is a new request and uses allowance again."
```

## Callers

- recoverSending (factory_watch.cpp): every note that adopts no reply gets `next_action` and `kept_files` from these.
- cellStates (factory_run.cpp): a "sending" cell with no note and no live runner gets `next_action` from these, with `unmatched`
  from the same receipt check as the recovery (replyReceiptMismatch).

## Unchanged

State, class, code, spend, events, record.json, the receipt checks and the adopted route of MG-1373. No new CLI command or MCP tool.
