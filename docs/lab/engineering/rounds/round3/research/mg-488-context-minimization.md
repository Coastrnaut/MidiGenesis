# MG-488 Context minimization: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S438, S437). Each
was read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased. S441 (Anthropic, mitigating
prompt injection) also informs the JSON encoding of user-authored strings and is registered with MG-489.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S438 | ICO, Principle (c): Data minimisation | Key points; deciding what is adequate, relevant and limited | Keep data adequate, relevant and limited to what the purpose needs. Decide this from a clear purpose and review it. | A scoped task's purpose is its selection, so the request carries the selected tracks and bars, their locks and the musician's constraints. Anything else is a summary, and only when the musician opts in. | The whole-song summary every time (rejected: more than needed); every note of the song (rejected). | `test_context_minimization` onlySelectionShared, widerContextOnlySummaries. |
| S437 | OWASP, LLM02:2025 Sensitive Information Disclosure | Sanitization; access controls | Sanitize and minimize before processing, give least-privilege access to data, and limit the model's access to external data. | Private tracks and regions are removed before anything else, and the metadata map is never read. The shared privacy layer refuses raw audio and file content, so a careless caller cannot leak files. | Redact private notes afterwards (rejected: easy to miss a path); strip raw media silently (rejected: hides data loss). | `test_context_minimization` privateRegionsNeverShared, metadataTitleAndNamesNeverByDefault, privacyLayerRefusesRawMedia; `test_context_chain`. |

Limitations: S438 is guidance about personal data. Unreleased music is treated with the same care as a design choice,
not a legal claim. The raw-media detector is deterministic and conservative: a 256-character base64 run, a data or
file URI, a known audio or MIDI signature, or a NUL byte. It cannot recognise every encoding of media, so the
symbolic-only design of the requests remains the primary control.
