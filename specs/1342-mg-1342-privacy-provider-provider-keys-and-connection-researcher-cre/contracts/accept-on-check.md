# Contract: accept on check (song experiment runner, tool arm)

- Option `--accept-on-check yes|no`, default `no`. `yes` with an arm other than `tool_use` or with the CLI backend: usage
  error, nothing runs, nothing is sent.
- An accepted check = a `window_check_draft` call whose result JSON has `"accepted": true`.
- With `yes`: the attempt ends after the tool turn holding the first accepted check; no further request in that
  attempt; the window answer is that call's `draft` string byte for byte; the harness validation runs once on it.
- Records: answers.jsonl `answer_source: "check"`, `from_check: <n>`; result.json `accept_on_check: true`. With `no`:
  every record byte-identical to today.
