# MG-566 Provider consent and privacy race: evidence

Source base: the MG-565 commit (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC + Qt
6.11.1, other worktree builds running concurrently (builds at -j 6 by the lead's memory instruction). Light-check policy:
Release build + targeted ctest; the feature changes no product code (test only) and nothing in the Qt-free core.

No real provider was contacted. The endpoint is tests/support/mock_http_server.h on 127.0.0.1 (protocol only, never a
model); the adapter (OpenAI-compatible, "require consent for local servers"), the provider factory chain (validation,
audit, privacy, budget, consent gate) and the guarded transport are the production code.

| Log | What |
|---|---|
| build-red.log | First builds of the test (one compile error fixed: the chat turn field is `text`) |
| red-phase.log | First run: both slots refused at the adapter ("allow network use for this destination and model first") because the test chain lacked the embedded consent check the studio also sets (`consentCheckFor`, src/gui/provider_studio.cpp); a test-fixture gap, not a product defect - the adapter correctly refused to send without its own check |
| build-release.log, test_fault_consent_race-output.txt | Final build and QtTest output |
| ctest-release.log | Targeted Release ctest (consent race, consent, consent gate, provider integration gate, provider factory, request journal, governance, docs): 61/61 passed; after replacing the sample path in the privacy prompt with a non-profile path (D:Studio...) the test was rebuilt and rerun (appended, 1/1) |
| analyze.md | /speckit-analyze report |

Checkpoints (contracts/consent-race-oracle.md), all met:

| Checkpoint | Server requests | Transport attempts since start | Other |
|---|---|---|---|
| completed request | 1 | 1 | result stored as a journal receipt (1 available proposal) |
| running request, consent withdrawn while the server held it | 2 | 2 | ended `provider.cancelled` |
| 2 queued requests | 2 | 2 | each refused (consent required) before the transport |
| branch switch + edit on the alternative | 2 | 2 | |
| restart (reloaded consent store, recovery scan) | 2 | 2 | persistent grant gone; stored result present; new chain refused |
| new explicit session grant, one request | 3 | 3 | ok |

Privacy slot: the transmitted body equals the chain's payload preview byte for byte; a fake key-like secret, a Windows
user path and an e-mail address typed into the prompt were redacted (report: 1 secret, 1 path, 1 e-mail); the body has
exactly two messages; after withdrawal the same request was refused and nothing more reached the server.

Convergence slot `sessionGrantEndsAtRestart`: a session-only grant is gone after a restart (consent store reloaded from the same settings file); the chain refuses and nothing reaches the server.

Product outcome: no defect found.

Limits: single-thread deterministic interleavings (withdrawal fired from the transport's own wait); only the local
adapter is driven (the Claude adapter shares the gate but is not exercised here); no legal compliance claim.
