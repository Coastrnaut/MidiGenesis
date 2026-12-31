# Data model

No new record. A revision request keeps its states:

```text
saved -> sent (outcome unknown) -> stored | refused | failed
```

| Name | Where | Meaning |
|---|---|---|
| running requests | memory of the program | numbers of the requests whose answer is awaited; empty after a restart |
| outcome | song | exactly one for each send, written by the background step, or by the open panel when that failed |
