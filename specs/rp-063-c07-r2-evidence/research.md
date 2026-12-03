# Research: Evidence C07-R2

- **Decision**: IteraSong stays partial for R2; SeraEdit is the only direct R2 link.
  **Rationale**: round-2 review ("state consistency" undefined, no injected failure). **Alternatives**: count it with a
  caveat (rejected: the finding does not entail the reason).
- **Decision**: Bounded crash search, planned query set (>= 6, >= 2 sources), all logged with the tag C07-R2:
  OpenAlex `search=` "crash consistency music editor", "digital audio workstation crash recovery", "atomic save
  music notation software", "collaborative music editing transaction rollback"; Crossref `query.bibliographic=`
  "DAW project file corruption crash"; WebSearch "score editor crash partial edit study pdf".
  **Rationale**: the claim and gaps already assert absence; the brief requires a query trail for any no-direct closure.
  **Alternatives**: skip because R2 already has a direct link (rejected: the direct link does not cover crashes, the
  reason's own proviso).
- **Decision**: Screening rule for hits: include only peer-reviewed or clearly marked preprint studies with OA full
  text that test partial-change avoidance under failure in music software; general app crash-consistency studies are
  indirect and kept only if they add beyond Pillai et al.; documentation and marketing excluded.
  **Rationale**: worker brief "what counts". **Alternatives**: none.
- **Decision**: `no_direct_search` record shape: {question, sources[], queries (count and log reference), date,
  outcome}. **Rationale**: umbrella spec's no-direct closure. **Alternatives**: free-text note only (rejected: not
  checkable).
- **Decision**: Add to the reason's note that Gray, Haerder and Reuter, and Pillai also support C09.
  **Rationale**: round-2 claim comment. **Alternatives**: leave to the node only (rejected: both places need it).
