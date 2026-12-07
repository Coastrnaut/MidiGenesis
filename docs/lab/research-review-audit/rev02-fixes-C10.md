# REV-02 fixes for C10

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 213 | C10-R1 | doi:10.1145/3359591.3359737 | locator, entailment, limitations | audit: locator, entailment, limitation; the existing counterevidence (collaboration as a utility given up) is miscast per the audit; left unchanged under the add-only rule, for the lead |
| 214 | C10-R1 | doi:10.1109/TSE.2008.88 | entailment, counterevidence | audit: entailment, limitation |
| 215 | C10-R1 | doi:10.1007/978-3-642-55415-5_38 | entailment | audit: entailment |
| 216 | C10-R1 | doi:10.18653/v1/2025.naacl-long.173 | directness, limitations | audit: entailment, directness, limitation |
| 217 | C10-R1 | arxiv:2604.12064 | limitations | audit: entailment, limitation |
| 218 | C10-R1 | doi:10.56553/popets-2026-0015 | entailment, limitations | audit: entailment, limitation |
| 220 | C10-R2 | arxiv:2310.07298 | entailment, limitations | audit: entailment, limitation |
| 221 | C10-R2 | doi:10.1145/3613904.3642385 | entailment, limitations | audit: entailment, limitation |
| 222 | C10-R2 | doi:10.18653/v1/2025.findings-acl.1343 | entailment, limitations | audit: entailment, limitation; the 2,849 cases (25.2%) are the subset kept to manage inference costs (p. 5) |
| 223 | C10-R2 | doi:10.1145/3730567.3732912 | finding, locator, entailment, limitations | audit: finding, locator, entailment, limitation |
| 225 | C10-R2 | arxiv:2610.41045 | finding, entailment, limitations | audit: finding, entailment, limitation |
| 227 | C10-R3 | doi:10.1145/3605764.3623985 | finding, entailment, limitations | audit: finding, entailment, limitation |
| 228 | C10-R3 | arxiv:2503.18813 | entailment, limitations | audit: entailment, limitation |
| 229 | C10-R3 | arxiv:2504.11703 | entailment, limitations | audit: entailment, limitation |
| 230 | C10-R3 | doi:10.1109/eit68936.2026.11670372 | locator, limitations | audit: locator, entailment, limitation |
| 231 | C10-R3 | doi:10.52202/079017-2636 | entailment, directness, limitations | audit: entailment, directness, limitation |
| 232 | C10-R3 | doi:10.14722/ndss.2025.241131 | finding, entailment, limitations | audit: finding, entailment, limitation |
| 233 | C10-R3 | doi:10.18653/v1/2025.findings-naacl.395 | directness, limitations | audit: entailment, directness, limitation |
| 234 | C10-R4 | arxiv:2407.11438 | entailment, limitations | audit: entailment, limitation |
| 235 | C10-R4 | doi:10.1145/3613904.3642385 | entailment, limitations | audit: entailment, limitation |
| 236 | C10-R4 | doi:10.1609/aies.v8i3.36735 | entailment, directness, limitations | audit: entailment, directness, limitation |
| 237 | C10-R4 | doi:10.18653/v1/2025.acl-long.1227 | entailment, limitations | audit: entailment, limitation |

## Not applied
- link 216 (C10-R1): entailment not applied; the current entailment already limits the link to hybrid local-plus-remote evidence, the narrowing the note asks for; the note's other point is directness, which was applied.
- link 217 (C10-R1): entailment not applied; the note states the source supports the narrowed reading already in the entailment; no narrower wording is given.
- link 230 (C10-R3): entailment not applied; the current entailment already states the narrowing the note describes (no separation of default-deny from deny-listing; allowlist block close to a design property of the chosen domain).
- link 233 (C10-R3): entailment not applied; the current entailment already limits the link to the exposure premise and says no allowlist or flow policy is tested, as the note states.

## Reason wording for the lead
- C10: No link is inaccurate or fails to support its reason. Weakest: C10-R3 has one destination-level test (Silent Egress, a 7B model and a clearly external domain); the rest are tool-level policies from the AgentDojo family or isolation that depends on users refusing warned prompts (IsolateGPT), and AgentDojo and Zhan are indirect, not direct. C10-R4 prevalence now rests on indirect evidence only, since Tran (a perception survey) is indirect. C10-R1 has no source measuring traffic.
- C10-R1: R1: no provider call is not proof of no network connection; in-process mocks and short idle miss DNS, libraries and delayed traffic [confirmed]: All six R1 sources are design arguments (Kleppmann, Spiekermann, Hoepman) or hybrid or remote LLM measurements; none captures application traffic, and local-only zero leakage holds by construction.
- C10-R2: R2: compare actual received payload fields, not declared categories; minimised data may still identify [confirmed]: Sources measure free-text chat prompts or third-party GPT Actions, not structured plans or tool results. Staab, LLM-Redactor and Wang show residual inference after redaction. No source bears on song.notes payloads.
- C10-R3: R3: an allowlist cannot prevent allowed-provider forwarding, relays or tool-mediated leakage; do not generalise [confirmed]: Silent Egress's authors name compromised trusted domains, subdomain takeovers and open redirects; its allowlist win is against a domain chosen to be clearly external. Other sources are tool-call or flow policies (AgentDojo family) or permission-gated isolation, not host allowlists.
- C10-R4: R4: default-off local transcripts do not constrain providers, OS logs or backups; verify disk lifecycle and deletion [confirmed]: No source evaluates a local transcript store, its retention or its deletion. The four links show only that chatbot content is sensitive (largely indirect) and that agent memory can be extracted under query access.
- C10: Disposition: privacy-by-design rationale, not empirical privacy assurance [confirmed]: 22 of 24 links support their entailment only narrowly. The evidence fits a design rationale with stated provisos, as the revised claim now concedes.
