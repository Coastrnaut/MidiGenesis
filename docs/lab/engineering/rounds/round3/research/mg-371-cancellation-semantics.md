# MG-371 Cancellation semantics: research notes

Round 3 research note for cancellation. Two new sources (S685, S686) and two registered sources (S070, S680) inform
MG-371.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S685 | Microsoft Learn, Cancellation in Managed Threads (.NET) | Introduction; "Listening by Polling"; "Listening by Registering a Callback"; "Listening by Using a Wait Handle" | One requesting object cancels all copies of a token with one call; listeners respond by polling, by a fast registered callback (to unblock operations such as web requests) or by waiting on a handle; a cancelled token cannot be reset. | One signal per session run reaches providers (callback), stream consumers (polling between events) and waiting workers (interruptible wait) at once. | A bare atomic flag (rejected: no prompt wake-up, no provider callback). | `test_cancellation` propagation, mid-stream, wait |
| S686 | cppreference, std::stop_token (C++20) | Page overview | The C++20 stop source / stop token / stop callback trio provides thread-safe stop requests, callbacks on request, and interruptible condition-variable waits. | The signal is built on the standard trio; no custom threading primitive. | A custom mutex/flag class (rejected). | `test_cancellation` wait < 1 s |
| S070 | Anthropic, Streaming messages (registered) | "Error events"; "Error recovery" | Streams may end with error events or be interrupted; recovery is a new continuation request built from the captured partial response. | A cancelled stream is never a result; its request is recorded response-incomplete (MG-341) and any continuation or retry is the person's decision. | Treat the partial text as the result (rejected). | `test_cancellation` mid-stream |
| S680 | Horvitz (CHI 1999) (registered) | Critical factor 6 | Efficient direct termination of automated services. | Cancel acts immediately on every worker and provider. | | `test_cancellation` |

Limitations:

- Scripted providers and scripted SSE chunks; no real network transport is exercised.
