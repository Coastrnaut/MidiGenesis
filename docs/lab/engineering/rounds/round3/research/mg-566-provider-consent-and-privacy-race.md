# MG-566 Provider consent and privacy race: research notes

Round 3 research note. One new source (S924) informs MG-566 and two earlier sources are reused (S435, S438); all are
recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S924 | Regulation (EU) 2016/679 (GDPR) | Article 7(3); Article 5(1)(c) | Consent can be withdrawn at any time, as easily as given, without undoing what was done before; data must be limited to what is necessary. | Withdrawal stops every new transmission at once (running request cancelled, queued refused) while completed results stay stored; only the minimized, redacted payload ever leaves. | Discard finished results (rejected); let queued work finish (rejected). | `test_fault_consent_race` |
| S435 (reused) | ICO: How should we obtain, record and manage consent? | Withdrawing consent | Withdrawal must be easy and take effect promptly. | The persistent grant is removed by withdrawal and stays removed after restart. | | restart checkpoint |
| S438 (reused) | ICO: Data minimisation | Key points | Only what is adequate, relevant and necessary. | The transmitted body equals the preview and carries only the request fields with secrets, paths and e-mail addresses redacted. | | `payloadMinimizedAndRedacted` |

Decisions without an external source:

- Transmissions are counted at two independent points: requests received by a scripted loopback server, and the
  process-wide transport attempt counters. The adapter and transport are the production ones, so the gate under test is
  the production gate; the server is protocol-only and never a model.
- "Running" is reproduced deterministically: the server holds the request and a timer on the same thread fires the
  withdrawal while the transport waits.

Limitations:

- Only the local OpenAI-compatible adapter (under "require consent for local servers") is driven; the Claude adapter
  shares the same gate and factory but is not exercised here. Single-thread interleavings only. No legal compliance claim.
