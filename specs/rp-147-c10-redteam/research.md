# Research decisions: RP-147

- **Decision**: OpenAlex `/works?search=` with `per-page=10`, pages 1 and 2 (20 hits), default relevance sort; Crossref `/works?query=&rows=15` for the (X) queries. **Rationale**: brief-allowed sources and the lead's per-page cap of 10; two pages give >= 15 screened. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: screening stance assigned from title+abstract by the agent, against the original reason text (spec Clarifications). **Rationale**: transparent and re-checkable. **Alternatives**: keyword auto-coding (too noisy).
- **Decision**: verification reads OA PDFs via text extraction (pypdf if available, else the Read tool on PDF pages). **Rationale**: the locator must be read by the agent.
- **Decision**: identity = OpenAlex id + Crossref DOI (or DataCite DOI 10.48550/arXiv.* for preprints).
- **Decision**: directness per paper convention (privacy/agent/tool/provider mechanism tested in LLM agents or applications = direct; general software/web privacy measurements = indirect).
- **Decision**: base rate counted per reason (and "claim") over unique screened works; irrelevant counted in `screened` only.
- **Decision**: well-known candidate works found by search but beyond the top 20 may be added by targeted title lookup; such lookups are logged as source `openalex-title` with reason and screened=1.

## Deviation recorded during implement (2026-12-03)

- **Event**: the first OpenAlex works-search call returned HTTP 429 (the key's daily budget was exhausted, Retry-After about 31,170 s). It is logged with hits null.
- **Decision**: run the preregistered queries unchanged on Crossref (rows 20, all 44 queries, so >= 15 screened each) plus DataCite arXiv (page size 10); resolve OpenAlex identity of included works by singleton DOI lookups (logged as `openalex-id`), which stayed within the key's remaining budget. No keyless OpenAlex calls were made to get around the limit.
- **Effect**: Crossref relevance ranking is noisier than OpenAlex (more off-topic hits: 510 of 938 rows irrelevant); arXiv coverage comes from DataCite, whose phrase matching returned 0 hits for most long queries.

## Round-5 re-review outcome (2026-12-03)

- **Event**: the independent round-5 re-review (lit/review-round5-C10.json) checked the round-4 answers to this red team.
- **Decision**: no new red team; closure.new_red_team_needed is false because no reason was replaced or materially reworded since RP-147 (fix 1 adds a code-fact qualifier to R2's note). redteam-C10.json is unchanged.
- **Effect**: RT4-02 recoded b; stale 'awaiting re-review' strings removed; counts unchanged (R1 6/3, R2 6/2, R3 8/6, R4 4/2).
