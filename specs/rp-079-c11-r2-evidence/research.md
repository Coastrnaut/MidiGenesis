# Research: Evidence C11-R2 (RP-079)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Candidate roles
- **Decision**: Verma (arxiv:2610.33949) → C11-R2 `links`, direct; ReasonIF
  (doi:10.18653/v1/2026.findings-acl.1456) → C11-R2 `links`, indirect, only if the locator shows per-model
  compliance differences; ToolBeHonest (doi:10.18653/v1/2024.emnlp-main.637) → C11-R2 `contrary`; CoIn
  (arXiv 2505.13778) → C11-R3 `contrary`.
- **Rationale**: Verma measures, across nine vendor configurations, rejected request parameters, alias-only version
  reporting and differing schema-failure rates: the C11-R2 mechanism in LLM applications. ReasonIF supports only the
  general point that instructed limits are not uniformly followed. ToolBeHonest limits the reason (declared tool
  support does not predict functional capability). CoIn limits cost records (C11-R3), not capability support.
- **Alternatives**: Use ReasonIF or CoIn as budget-enforcement evidence (rejected: neither measures provider-side
  budget parameters; the review requires "documented, not measured").

## D2 Identity routes
- Verma: OpenAlex W7223812092 and arXiv ID; DataCite DOI 10.48550 only; single author confirmed from the PDF.
- ReasonIF: Crossref 10.18653/v1/2026.findings-acl.1456 and the ACL Anthology page.
- CoIn: Crossref for both `10.18653/v1/2026.findings-emnlp.363` and the recorded form, OpenAlex W4415020634; if no
  published record resolves, keep preprint status and move the DOI to `doi_unresolved`.
- ToolBeHonest: Crossref 10.18653/v1/2024.emnlp-main.637 and the Anthology page.

## D3 Full-text check
- Recompute the four sha256 values; read Verma Sec 3.2 and Sec 4.1 Table 2; ReasonIF Abstract, Sec 4, Fig. 2 and the
  word-limit rows; CoIn Abstract, Sec 1, Sec 5; ToolBeHonest Sec 4 Table 2. Note that Verma names 2026 model versions
  the implementer cannot check independently; record them as reported.

## D4 Argument note
- **Decision**: Entailment from JSONSchemaBench, Chen et al., Gao et al. (counted) and Verma (merged, pending): feature
  support and served behaviour differ per provider and version, so declared capabilities must be checked per provider
  and pinned version. Budget controls: documented only (Tran and Kiela, partial). Concede: no study evaluates
  request-time gating itself; checks catch unsupported requests, not weak answers (ToolBeHonest); validation retries
  absorbed most of Verma's failures; some detected deviations are small in task terms (Gao).
- **Alternatives**: Keep the current note (rejected: new contrary item changes the strongest concession).

## D5 Duplicate check
- Compare work_key, DOI and arXiv ID against all C11 reasons' links and contrary lists before merging.
