# REV-02 fixes for C12

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 264 | C12-R1 | arxiv:2305.05176 | entailment | audit: entailment |
| 265 | C12-R1 | arxiv:2407.01502 | entailment, limitations | audit: entailment, limitation |
| 266 | C12-R1 | doi:10.18653/v1/2025.findings-acl.1274 | entailment, limitations, counterevidence | audit: entailment, limitation |
| 267 | C12-R1 | arxiv:2503.04697 | locator, entailment, limitations, counterevidence | audit: locator, entailment, limitation; Figs. 12-13 confirmed on PDF p. 18; the referring text is on p. 16 |
| 269 | C12-R1 | arxiv:2609.28585 | entailment, limitations | audit: entailment, limitation |
| 270 | C12-R1 | arxiv:2502.02542 | finding, locator, entailment, limitations | audit: finding, locator, entailment, limitation |
| 271 | C12-R1 | doi:10.18653/2026.findings-emnlp.363 | finding, locator, entailment, limitations | audit: finding, locator, entailment, limitation |
| 272 | C12-R1 | doi:10.1109/hpca68181.2026.11408569 | entailment, limitations | audit: entailment, limitation |
| 273 | C12-R1 | doi:10.18653/v1/2023.emnlp-main.614 | entailment | audit: entailment |
| 274 | C12-R1 | arxiv:2507.02076 | entailment, limitations | audit: entailment, limitation |
| 275 | C12-R2 | arxiv:2401.00588 | entailment, limitations | audit: entailment, limitation |
| 276 | C12-R2 | openalex:W2111087562 | entailment, limitations | audit: entailment, limitation |
| 277 | C12-R2 | arxiv:2411.15997 | entailment, directness | audit: entailment, directness |
| 278 | C12-R2 | arxiv:2609.18112 | entailment, directness, limitations | audit: entailment, directness, limitation |
| 279 | C12-R2 | arxiv:2611.23558 | entailment, directness, limitations, counterevidence | audit: entailment, directness, limitation |
| 280 | C12-R2 | arxiv:2603.00356 | directness, counterevidence | audit: entailment, directness, limitation |
| 281 | C12-R3 | doi:10.1145/2080.357392 | entailment, counterevidence | audit: entailment, limitation |
| 282 | C12-R3 | doi:10.1145/568522.568525 | entailment | audit: entailment |
| 283 | C12-R3 | doi:10.1145/2429069.2429100 | entailment, limitations | audit: entailment, limitation |
| 284 | C12-R3 | arxiv:2611.23307 | entailment, limitations | audit: entailment, limitation |
| 285 | C12-R3 | arxiv:2609.29095 | entailment, directness, limitations | audit: entailment, directness, limitation |
| 287 | C12-R3 | arxiv:2608.02645 | entailment, directness | audit: entailment, directness |
| 289 | C12-R4 | doi:10.1609/aimag.v17i3.1232 | entailment | audit: entailment |
| 291 | C12-R4 | doi:10.52202/085713-4082 | entailment, limitations, counterevidence | audit: entailment, limitation |
| 292 | C12-R4 | doi:10.52202/085713-0793 | entailment | audit: entailment |
| 293 | C12-R4 | arxiv:2308.03688 | limitations | audit: limitation |
| 294 | C12-R4 | arxiv:2606.09863 | limitations | audit: limitation |
| 297 | C12-R4 | arxiv:2609.38699 | entailment, limitations | audit: entailment, limitation |

## Not applied
- link 280 (C12-R2): entailment not applied; the current entailment already reads 'Countable only for' the guaranteed-tenant protection and states the untested comparison, matching the note.
- link 296 (C12-R4): entailment not applied; the current entailment already restricts support to budget-dependent partial quality (forced-answer baseline) and says stop-reason reporting is not tested, as the note confirms.

## Reason wording for the lead
- C12: No reason rests on an inaccurate or non-supporting link. Softer risks: C12-R2 has no direct link once serving-side tenants are judged against a role spend-share proposition (all 6 indirect here; worker labels 4 direct), and several R2 sources argue against static per-consumer limits; C12-R3 has no link on LLM API resends or billing (all 6 indirect here; worker labels 2 direct). Two R1 findings drop 'up to' qualifiers (OverThink peaks, CoIn 94.7%).
- C12-R1: R1: a character-based input estimate may undercount billed categories; distinguish request-count bound, max-output bound, estimated reservation and actual billed usage [confirmed]: Sources show billed tokens are not readable from request text: up to 5x tokens per content across scripts (2305.13707), hidden reasoning tokens an order of magnitude above answers (2505.13778) and inflatable by context (2502.02542); advisory stops overrun nominal caps (2609.38699).
- C12-R2: R2: static allocations can starve necessary roles or waste resources; effect on success is empirical [confirmed]: VTC, FairServe and token pools all report fixed per-client limits under-utilize or throttle benign users; Duru uses adaptive admission; no R2 source tests static spend shares between roles of one application.
- C12-R3: R3: application-layer at-most-once does not prove exactly-once provider execution or absence of transport retries [confirmed]: 2609.29095 shows transparent client-side SDK retries cut exactly-once success from 72% to 50%; Birrell's RPC runtime retransmits beneath the caller; no R3 source studies LLM API calls or billing.
- C12-R4: R4: explicit cap/timeout/error reasons improve observability but normal completion can still omit work [confirmed]: False Success finds false completion claims in 44-52% and 75.8% of failures; MAST's premature termination and unrecognised completion end without a mechanical signal; AgentBench's 'Complete' means ended normally, not solved.
