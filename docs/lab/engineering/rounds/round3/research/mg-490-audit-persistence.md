# MG-490 Audit persistence: research notes

Round 3 research note. The source is registered in docs/lab/engineering/research/sources.json and source-register.md (S532). It was
read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S532 | OWASP, Logging Cheat Sheet | "Event attributes", "Data to exclude", "Protection", "Attacks on Logs: Integrity" | Record when, where, who and what for each event. Do not log session ids, tokens, passwords, keys or sensitive personal data directly: mask, hash or encrypt them. Protect logs at rest against tampering and deletion. | Each provider exchange is stored as provider/model/profile (where), session and role (who), time (when), and outcome, usage and SHA-256 fingerprints (what), with no text. Rows are append-only in the application. The one-time link to the result blob ties provenance to the exact music. | Redacted text in the audit (rejected: that is a transcript, opt-in under MG-491). Memory-only audit (rejected: lost on restart). | `core.provider_audit_standalone`, `test_provider_audit_sqlite`. |

Limitations: fingerprints identify content but cannot replay a model answer (MG-180 note). A user with file access can
edit the database: the audit is append-only through MidiGenesis, not tamper-proof. Candidate rows arrive with MG-363,
so candidate links are verified against rows seeded directly in a test. Only mock providers were used.
