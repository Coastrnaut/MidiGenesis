# Research: Argument node C03

- **Decision**: Warrant = R1 (rules encode constraints) + R2 (their parameters are followed, measured) make procedural
  engines a checkable realiser for an LLM plan; R3 (families differ in bias) says no single family suffices, so
  combining an LLM planner with procedural realisers is reasonable; R4 (seed recording, several seeds) makes the
  realisation repeatable and comparisons fair. None requires training. **Alternatives**: argue complementarity from a
  measured LLM+engine study (none exists; conceded).
- **Decision**: Strongest counterargument = `counterarguments.md` C03 (trained models match or beat hand-built
  systems; complementarity unshown), plus Yeh et al. 2021 if merged. Response: concession on quality, rebuttal on
  scope. **Rationale**: umbrella rule (defeats R1-R3's practical value at once).
- **Decision**: Experiments: X1 (72/72 and 60/60 byte-identical, one machine, fixed build) bears on R4; X3 (density
  rho 0.88-0.89 across 6 strategies; energy weak and thresholded) bears on R2 for this system. **Alternatives**: X2
  (constraint adherence; belongs to C01 unless attributed to engines).
- **Decision**: Edges: C03 -> C01 (realiser for compiled plans), C03 -> C02 (structure realised by engines), C03 ->
  C17 (same pillar), C03 -> C15/C16/C18 (control surfaces live in engine parameters), C03 depends-on C20 (pinned
  artifacts for reproducibility), qualified-by C13 (metrics diagnostic only).
