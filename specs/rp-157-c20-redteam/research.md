# Research decisions: RP-157

- **Decision**: run every preregistered query on Crossref `/works?query=&rows=20` (default relevance) and DataCite `/dois?query=&client-id=arxiv.content&page[size]=10`. **Rationale**: the OpenAlex works-search budget of the key is exhausted today (HTTP 429, seen by RP-147 earlier the same day); Crossref and DataCite are brief-allowed. **Alternatives**: OpenAlex without the key (forbidden: evading the limit), adding funds (forbidden), Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: one probe OpenAlex works-search call is made first and logged; if it returns 429 the deviation stands; OpenAlex is then used only for singleton DOI ID lookups of included works (logged `openalex-id`), stopping at the first 429.
- **Decision**: Europe PMC `search` only as a supplement for queries whose Crossref hits are mostly off-topic (e.g. publication-bias, statistics); logged as `europepmc`.
- **Decision**: screening stance assigned from title+abstract by the agent, against the original reason text. **Rationale**: transparent and re-checkable. **Alternatives**: keyword auto-coding (too noisy).
- **Decision**: verification reads OA PDFs via text extraction (pypdf if available, else pdftotext, else the Read tool on PDF pages). **Rationale**: the locator must be read by the agent.
- **Decision**: identity = Crossref DOI (or DataCite DOI 10.48550/arXiv.* for preprints) plus OpenAlex id where the lookup is allowed.
- **Decision**: directness for C20 = mechanism measured on computational research artifacts (research code, ML/AI or MIR research); music_domain only for music/MIR.
- **Decision**: base rate counted per reason (and "claim") over unique screened works; irrelevant counted in `screened` only.
- **Decision**: well-known works beyond the top hits may be added by logged targeted title lookups (`crossref-title` / `datacite-title`, screened=1 per accepted record).

## Deviation outcome recorded during implement (2026-12-03)

- **Event**: the logged OpenAlex probe (works search) returned HTTP 429, confirming the exhausted daily budget. No keyless calls were made and no funds were added.
- **Result**: all 44 preregistered queries ran unchanged on Crossref (44 calls, rows 20) and DataCite arXiv (44 calls, page size 10); 19 OpenAlex singleton DOI ID lookups with the bearer key succeeded (one, doi:10.1145/3736731.3746153, was issued by mistake and is logged); targeted Crossref/DataCite title or DOI lookups and one Europe PMC lookup are logged. 188 log lines in total.
- **Effect**: Crossref relevance ranking was noisy (708 of 944 screened rows irrelevant) and DataCite phrase matching returned 0 hits for most long queries, so arXiv coverage came mainly from targeted lookups. Stodden 2018 (PNAS), Gabelica 2022, Aczel 2018, Pham 2020, Sturm 2014, Liesenfeld 2024 and Arvan 2022 were screened but could not be verified from an open-access copy and are reported as leads only.
- **Text extraction**: pypdf is not installed; pdftotext (mingw64) was used on the cached PDFs; locators were read in the extracted text.

- Design-file refresh (2026-12-03): spec.md header refreshed to match delivery: work ran in the research worktree C:/GIT/MidiGenesis/.claude/worktrees/research-paper (branch research/paper).
