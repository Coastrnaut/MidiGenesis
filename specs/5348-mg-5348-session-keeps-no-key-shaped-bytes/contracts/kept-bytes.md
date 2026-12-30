# Contract: kept bytes of an operator session

| Bytes | `blobs/<sha256>` | record |
|---|---|---|
| hold `sk-ant-`, `sk-` + 20 of `[A-Za-z0-9_-]`, `bearer` (word start, any case) + space + a character, or `AKIA` + 16 of `[A-Z0-9]` | absent | hash and size as before |
| all others | the bytes | hash and size as before |

`rejected.jsonl` never holds the words of a request with a key. After a replay, `replay-check/` and `replay-scratch/` hold no file with one.

Same rule for a program's output, the files it wrote and the files that the operator placed (`inputs.jsonl`). A reader treats an absent file as
"not available": equal hashes match, others don't. It amends `specs/957-mg-957-operator-transcript-chain/contracts/transcript-files.md`.
