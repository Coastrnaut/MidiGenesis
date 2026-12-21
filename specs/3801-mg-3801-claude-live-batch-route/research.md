# Research: Live batch route to the Claude API

Official documentation, read 2026-12-21:

- https://platform.claude.com/docs/en/build-with-claude/batch-processing
- https://platform.claude.com/docs/en/api/creating-message-batches

Facts used:

| Fact | Where it is used |
|---|---|
| `POST /v1/messages/batches` with `requests`, each a `custom_id` (1 to 64 letters, digits, `-`, `_`) and `params` (the body of a normal request) | submission |
| The answer is a `message_batch` with `id`, `processing_status` (`in_progress`, `canceling`, `ended`) and `results_url` | submission, status |
| Results are lines of JSON with `custom_id` and `result`: `succeeded` with a message, `errored` with an error, `canceled`, `expired` | results |
| Results may come in any order | matching by name |
| `errored`, `canceled` and `expired` requests are not billed | booking |
| Results are available for 29 days after creation; request and response data are stored for up to 29 days | the retention statement |
| A batch can be stopped with `POST …/{id}/cancel` and then still ends later | stop |

None of this was tried against the provider.

## Decisions

**R1 The results address is built, not followed.** Decision: the program compares scheme, host and port of the address in the
answer with its own, then reads the documented path on its own address. Rationale: nothing from an answer decides where the
key goes. Alternative: contact the given address after a host check; one mistake in the check would leak the key.

**R2 Unclear means uncertain.** Decision: only 400 to 499 except 408 is a definite refusal. Rationale: MG-1330 never sends an
uncertain batch again and books it at the worst case, which is the cheaper mistake. Alternative: treat server errors as
refused; the batch may be running and cost money.

**R3 The route states retention.** Decision: the statement belongs to the route, and the sender refuses an offer without it.
Rationale: another provider has another rule, and a missing statement must stop the offer. Alternative: fixed text in the
offer; it would be wrong for another route and could be lost unnoticed.

**R4 One sender per window session.** Decision: the window keeps the sender and its open batches. Rationale: open batches must
count in later checks. Alternative: a new sender per offer, as in MG-1330's display-only control; it forgets open batches.

**R5 Exact payload.** Decision: one function builds the batch body for both the preview and the route. Rationale: the approval is
bound to the bytes. Alternative: approve each request alone; the sent bytes would differ from the approved ones.
