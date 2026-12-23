# Which providers allow a safe repeat of a request (RP-352, first half)

Desk note of 2026-12-23. No model call. "Safe" here means: the provider recognises the second request as the same one, so the answer
is not made, and not charged, twice. Pages were read on 2026-12-23 by web fetch. "Read in part" means a long page was not read to its end.
The product was read at main `c5a542995`; nothing was run.

## In short

- **No provider read here documents a key that makes repeating a message request safe.** Not Anthropic, not OpenAI, not LM Studio.
- **Their own libraries repeat anyway**, twice by default, also after a timeout or a dropped connection, where the first request may
  have been answered and charged.
- **The product's own HTTP paths are stricter than those libraries, and that fits the pages.** A request that may have arrived is not sent again.
- **One gap: the Claude Code route.** Claude Code repeats by itself, up to 10 times by default. The product does not limit this and does not
  record it as a repeat.

## Providers

| Provider | Key for a safe repeat | What its own library or program repeats, and how often | Charge for a request that broke off | Pages |
|---|---|---|---|---|
| Anthropic, Messages API | none documented in the message reference or the error page. The Python library makes a key of its own for repeats, but no header name is set for it, so it is not sent | up to 2 repeats: connection errors, timeouts, 408, 409, 429, 500 and above; `x-should-retry` decides first. An error inside a stream is not repeated | failed requests are not charged; one that was going to succeed is, if the client leaves: "that request is still charged" [4] | 1, 2, 3, 4 |
| Anthropic, Go library, `create` of lasting objects (for example agents) | none; it repeats less instead | only a 429 and "cannot connect". These are the two cases where, the page says, the API has not processed the request. Messages are repeated as in the row above | not stated | 5 |
| Anthropic, Resumable Messages (beta) | no. A token continues a paused answer. It may be sent again after a failure, but each repeat makes new output | not stated for a failed resuming request | "The API bills each retry that it serves" [6] | 6, 7 |
| Anthropic, Message Batches | none found. `custom_id` names a request inside one batch; the page does not say that it stops a second batch | not stated | errored, cancelled and expired requests are not billed | 8 |
| Claude Code (`claude -p`) | none mentioned | "up to 10 times with exponential backoff" [9]: server errors, overload, timeouts and dropped connections before any answer, short-term 429. After thinking but before text: up to 2 times. After a finished text block or tool call: not | not stated | 9, 10, 11 |
| OpenAI | none for message requests in the overview, the error guide or the Python README. `X-Client-Request-Id` only helps support find a request. In the Python and Node libraries the header name for a key is not set | up to 2 repeats: connection errors, timeouts, 408, 409, 429, 5xx | not mentioned | 12, 13, 14, 15 |
| LM Studio, OpenAI-compatible and own REST server | not mentioned | not mentioned. An OpenAI library pointed at it would bring its own 2 repeats (inferred) | not mentioned; the model runs on the user's computer | 16, 17, 18 |

OpenAI's error guide gives the rule in its own words: "Don't retry while the outcome is unknown." [13]

"Not mentioned" is not "does not exist". Whether a server silently ignores or honours an unknown key was not tested. Other
OpenAI-compatible servers (vLLM, llama.cpp, Ollama and hosted ones) were not read.

## What the product does (read at main)

| Place | When it sends again | Fits the pages? |
|---|---|---|
| Shared retry rule, `src/ai/provider/resilience.cpp` (`isAutoResendable`, `decideRetry`) | only a rate limit (429), never a spend limit, and only if `x-should-retry` allows it. At most 5, default 2 | yes. The Go page says that a 429 was not processed |
| Studio and shared chain, `src/qt/provider_factory.cpp:282`, `src/qt/studioprefs.cpp:134`, `src/gui/ai_connection.cpp:302` | never: the number of repeats is set to 0 | yes, stricter than needed |
| Durable rule, `src/workspace/retry_policy.cpp:39-85` | only a host name that could not be looked up. 500, 502, 503, 408, 504, timeouts and cut connections go to the person; 429, 529 and spend limits pause | yes. In `src` its only caller outside its own file is an offline lab command with a mock provider |
| Rejected key, `src/ai/keys/keyfile.cpp:365` | a 401 or 403 with a key file: the same request with the next account's key, with a notice | yes. The request was refused, and failed requests are not charged |
| Several keys, `src/ai/keys/key_ring.cpp:742-755` | never: one call; the next request may use the next key | yes |
| HTTP layer, `src/qt/llm.cpp:453-457` | never: a body that was sent is not written twice; the result is "outcome uncertain (may be charged)" | yes. This is Anthropic's case of a client that leaves |
| Compose, `src/ai/ai.cpp:327` | not after a failed call (MG-2570). A readable but invalid plan gets a new, different request | yes |
| Factory with Claude Code, `src/ai/factory/factory_run.cpp:4` | "a failure is recorded, never retried" | true for the factory, **not for Claude Code below it**, see next part |

## The gap: Claude Code repeats below the product

1. Claude Code repeats server errors, timeouts and dropped connections by default (page 9). In those cases the first request may have been processed.
   The product forbids itself exactly this repeat on its other paths.
2. The product does not set a limit. `CLAUDE_CODE_MAX_RETRIES` occurs nowhere in `src` or `include`. `buildCliEnvironment`
   (`src/ai/provider/claude_cli_args.cpp:205`) passes on only a fixed list of variables, so a value set by the user does not reach the program either.
3. The product does not see it. Claude Code writes a `system/api_retry` line with attempt number and error before each repeat (page 11).
   `src/ai/provider/claude_cli_stream.cpp:321` counts such a line under "unknown events". Only the retry after Claude's safety check
   (MG-4119) is recognised, and that is another thing.
4. **What follows:** a song record can say that nothing was sent again although Claude Code sent several requests. Usage of the login may
   be higher than one request explains.

Not known: whether this has happened in a recorded song (the streams were not opened), and whether a repeated request counts twice against the login's
usage (the pages do not say). Page 10 does not say what the value 0 does.

**Ready row for engineering** (no open or finished item names it; searched main's ledger for the variable and the event)

- **Title:** Claude Code's own repeats are limited and recorded.
- **Question:** how often does Claude Code send a request again below the product, and is that shown?
- **Acceptance:** (a) each `system/api_retry` line is counted by error and status in the song's record and shown with the result; (b) a stand-in
  stream with two such lines gives 2, and one without gives 0; (c) the number of repeats allowed is passed to the program on purpose
  and written in the record; (d) one real start confirms what the chosen value does, since the page does not describe 0.
- **Who:** engineering. The owner chooses the number: 0 follows the rule "no automatic resend of uncertain requests"; a
  higher number loses fewer songs in a long unattended run.

## Consequences for open items

- **MG-1364, AC-1** asks for a resend "only with idempotency key" after a status check. No provider read here documents such a key, or a way to ask
  for the state of a message request. So in practice the test must be: without a documented key there is no automatic resend. Proposed as a note, not edited.
- **RP-352:** "closed: safe-repeat note written (safe-repeat-note.md: no provider read documents a safe-repeat key); variation between runs is RP-344;
  none of 95 pairs was equal (manuscript.md:2086)". The second half of its acceptance, the table of repeated runs, is not done here.
- **Papers: no pair.** The sentences on resending (manuscript 360-361 and 434; technical report 440-455 and 610) speak of the pinned and RC1 builds
  and of the application, and stay true. If a later version describes the Claude Code route, it must not say "no automatic resend"
  without naming Claude Code's own repeats.

## Pages

1. https://platform.claude.com/docs/en/api/errors (whole page searched) and https://platform.claude.com/docs/en/api/handle-errors
2. https://platform.claude.com/docs/en/api/messages/create (whole page)
3. https://raw.githubusercontent.com/anthropics/anthropic-sdk-python/main/src/anthropic/_base_client.py (read in part) and `_client.py` beside it
4. https://support.claude.com/en/articles/8977456-how-do-i-pay-for-my-claude-api-usage
5. https://platform.claude.com/docs/en/cli-sdks-libraries/sdks/go
6. https://platform.claude.com/docs/en/build-with-claude/resumption-troubleshooting
7. https://platform.claude.com/docs/en/build-with-claude/resumption
8. https://platform.claude.com/docs/en/build-with-claude/batch-processing (searched for the terms only)
9. https://code.claude.com/docs/en/errors (read in part, with the section "Automatic retries")
10. https://code.claude.com/docs/en/env-vars (read in part)
11. https://code.claude.com/docs/en/headless
12. https://developers.openai.com/api/reference/overview.md
13. https://developers.openai.com/api/docs/guides/error-codes
14. https://raw.githubusercontent.com/openai/openai-python/main/README.md and `src/openai/_client.py`
15. https://raw.githubusercontent.com/openai/openai-node/master/src/client.ts (read in part)
16. https://lmstudio.ai/docs/developer/openai-compat
17. https://lmstudio.ai/docs/developer/openai-compat/chat-completions
18. https://lmstudio.ai/docs/developer/rest

Most pages were read through a tool that answers questions about a page, so a missed sentence is possible. Pages 1, 5, 6, 7 and 11 came as full text.
No project detail was sent in any request.

## Second reading by the research lead (2026-12-23, 07:29 EST): it has happened

I counted `system/api_retry` lines in the saved streams of the factory runs (script: only the event's own fields were read, no reply text).

- **3 of 923 sends hold one repeat each:** funk songs 238, 260 and 276 (lane f200, cells 038, 060, 076; 2026-12-20; Claude Code 2.1.353, Opus 5.5).
- Each time: attempt 1 of at most 10, after about half a second, error "unknown", no status. So the first request had no answer, and whether it was processed is not known. That is the case that the owner's rule means.
- Their records say `attempt` 1 and class `ok`. The repeat is nowhere named, only counted among 428 to 488 "unknown events".
- **The songs stay valid:** the reply kept is one whole reply. Only the statement "sent once" is not right for them.
- No overload or usage limit led to a repeat in these streams.

**Ruling for research's own sends (X3, X4):** the number of repeats per arm is counted from the streams and reported. If the program can limit them by then, the limit is 0 and is named in the addendum.

**Added 07:39 EST:** no repeat in the 18 streams of the Claude Code arm, nor in the X3 start of 19 December. The three songs belong to Factory-200. Rulings: 260 in `rulings-2026-12-10.md`.
