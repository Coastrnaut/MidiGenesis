# MG-487 Payload inspector: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S436, S437). Each
was read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased. The MG-179 research (redaction,
retention disclosure) remains the basis for what the payload contains.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S436 | NIST, FIPS 180-4 Secure Hash Standard | Publication page, Abstract | The standard's hash algorithms produce message digests that reveal whether a message changed after the digest was computed. | Bind the approval to the SHA-256 of the exact body bytes and the destination URL, and check it in the adapter immediately before transmission. Then what is sent equals what was previewed, whatever changed in between. | Compare request objects (rejected: builder differences escape); canonical JSON comparison (rejected: the bytes are what leaves). | `test_payload_inspector` approvedPayloadIsSentByteForByte, changedPayloadIsRefused. |
| S437 | OWASP, LLM02:2025 Sensitive Information Disclosure | Prevention and Mitigation: sanitization; user transparency | Sanitize and minimize data before it reaches a model, and tell users what is shared and kept. | Show the musician the redacted body, the masked headers, the destination and the retention summary, with sharing toggles that re-render the payload live. | A category summary only (rejected: it does not show the data). | `test_payload_inspector_dialog` togglesReRenderTheActualPayload, dialogShowsPayloadWithNamedControlsAndNoSecrets. |

Limitations: a digest detects change but does not authenticate. The binding is an in-process guarantee against a
preview/send divergence, not protection against a compromised process. The studio check request contains no song
data, so in the studio the sharing toggles do not change that particular payload. The dialog test shows their effect
on a request that carries score context.
