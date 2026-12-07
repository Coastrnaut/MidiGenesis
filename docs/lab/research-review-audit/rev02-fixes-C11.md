# REV-02 fixes for C11

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 240 | C11-R1 | arxiv:2211.09110 | counterevidence | audit: limitation |
| 241 | C11-R1 | arxiv:2405.14782 | entailment, limitations, counterevidence | audit: entailment, limitation |
| 243 | C11-R1 | doi:10.18653/v1/2025.findings-naacl.282 | directness | audit: directness |
| 244 | C11-R1 | arxiv:2510.11977 | limitations | audit: limitation |
| 246 | C11-R1 | doi:10.48550/arxiv.2506.09501 | directness, limitations | audit: directness, limitation |
| 247 | C11-R1 | arxiv:2601.06118 | entailment, limitations | audit: entailment, limitation |
| 248 | C11-R2 | arxiv:2501.10868 | limitations | audit: limitation |
| 250 | C11-R2 | doi:10.1162/99608f92.5317da47 | limitations | audit: limitation |
| 251 | C11-R2 | arxiv:2410.20247 | limitations | audit: limitation |
| 252 | C11-R2 | arxiv:2610.33949 | limitations | audit: limitation |
| 253 | C11-R2 | openalex:W7202357543 | finding, locator, entailment, limitations | audit: finding, locator, entailment, limitation; Claude 4.6 immutable identifiers confirmed in the source text |
| 254 | C11-R3 | arxiv:2305.05176 | limitations | audit: limitation |
| 255 | C11-R3 | arxiv:2407.01502 | directness, limitations | audit: directness, limitation |
| 256 | C11-R3 | arxiv:2404.14618 | entailment, limitations | audit: entailment, limitation |
| 257 | C11-R3 | arxiv:2601.06007 | finding, entailment, limitations | audit: finding, number, entailment, limitation (number corrected in finding); 41-80% is Table 1 best mode; 27.8-81.4% across strategies (Table 2), confirmed in the PDF |
| 259 | C11-R4 | doi:10.18653/v1/2024.findings-acl.664 | entailment, limitations | audit: entailment, limitation |
| 260 | C11-R4 | doi:10.1162/99608f92.5317da47 | limitations | audit: limitation |
| 263 | C11-R4 | openalex:W7242542998 | entailment, directness, limitations | audit: entailment, directness, limitation |

## Not applied
- none

## Reason wording for the lead
- C11-R3: C11-R3 latency clause: rests only on Lumer et al. (link 257), whose 41-80% cost range is best-mode only (27.8-81.4% across strategies) and whose cost-versus-latency divergence is clear only for GPT-4o; there is no inaccurate link, but this clause is thin.
- C11-R2: C11-R2 alias sentence: Abraham and Bucknall (link 253) drops Anthropic's 'partial' M1 and omits the paper's statement that Anthropic's dateless identifiers since Claude 4.6 are fixed snapshots, so the claim's 'recorded names can be aliases' needs wording that separates convenience aliases from those identifiers.
- C11-R1: R1: a common client contract exposes differences but does not remove server-side runtime, quantization and model confounds; the unit should be model-plus-deployment configuration [confirmed]: Yuan (12 runtime configs, BF16), Gao (11 of 31 endpoints) and HAL hurdle 4 show that differences below the contract persist; HELM and Biderman show fixed prompts interact with models. The revised claim already adopts the configuration unit.
- C11-R2: R2: separate reported, documented, assumed and probed capabilities; pin exact version, runtime, quantization, sampling; flags are not proof [confirmed]: JSONSchemaBench shows declared coverage only bounds empirical coverage; Verma shows aliases returned and temperature rejected; Abraham shows no external served-model check, though Anthropic's newer IDs are documented as fixed.
- C11-R3: R3: compare total cost per attempted and valid output incl. local compute; cache/load/hardware confound latency; record distributions; dated prices [partly confirmed]: The sources confirm cache and load confound TTFT (Lumer, HAL A4.2) and that prices vary and change (FrugalGPT, HAL). None measures cost per valid output or local compute, and the latency evidence is one n = 40 preprint.
- C11-R4: R4: excluding infrastructure failures can bias success; present intention-to-treat, conditional and infrastructure rates; keep format failures in overall performance [confirmed]: Chen Table 4 shows both readings (10% vs 70%); HAL hurdle 5 and StableToolBench show infrastructure failures depress scores; Lian shows parser misses create apparent effects. All support reporting both rates rather than excluding.
