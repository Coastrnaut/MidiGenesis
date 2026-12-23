# Data Model: MG-1342

- **FullSongOptions.acceptedDraftOf** (not stored): given an executed tool call and its outcome, the exact draft text when
  the call is an accepted check, else nothing. Empty = off.
- **WindowAttempt.fromCheck** (int): -1 = the answer is the model's final text; n >= 1 = the answer is the draft of the
  attempt's n-th tool call.
- **answers.jsonl row**: `answer_source` in {provider, checkpoint, check}; `from_check` (only with `check`).
- **result.json**: `accept_on_check: true` only when the option is on.
- State per attempt: tool turns -> (accepted check) -> stop -> harness validation -> passed | quarantined.
