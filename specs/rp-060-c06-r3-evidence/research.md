# Research decisions: RP-060 (C06-R3)

## D1 Verification order
- **Decision**: as RP-058 D1; the 2026 EMNLP DOI is resolved as in RP-059 D2.

## D2 Placement
- **Decision**: `links`: Another Turn (best turns early, later turns degrade), multi-turn code generation (compute
  optimality lost after 3 turns at fixed budget), ProCo (fewer than 3 iterations needed; cap 3). `contrary`: Snell et
  al. (gains continue over long revision chains), MINT (model-dependent: some plateau after turn 2, others rise to 5).
- **Rationale**: spec clarifications; placement follows the finding as read.
- **Alternatives**: MINT as a link for its plateauing models (rejected: selective use of a mixed result).

## D3 Directness
- **Decision**: all indirect (no music); scout labels in `scout_directness`; counted round-1 labels flagged, not edited.

## D4 Transfer limits
- **Decision**: Another Turn's uninformative feedback and ProCo's math/QA tasks are stated in `limitations`; the
  multi-turn code study's budget framing is stated as cost, not quality.

## D5 No-direct trail
- **Decision**: >= 6 queries over >= 2 sources: "music generation iterative refinement rounds", "LLM composition
  multi-turn feedback", "symbolic music self-refine iterations", "music LLM critique loop number of iterations",
  "MIDI generation revision rounds", one chaining step from CRITIC or Self-Refine citing works with music terms.

## D6 Argument note
- **Decision**: <= 4 sentences: (1) diminishing returns in CRITIC, Self-Refine, Self-Debug, plus merged support
  (pending re-review); (2) extra rounds can degrade or waste budget (Another Turn; multi-turn code); (3) concession:
  Reflexion, debate, Snell and MINT show gains can continue, so the bound is task-dependent; (4) therefore a small bound
  is a cost-quality setting to measure, not a proven optimum.
