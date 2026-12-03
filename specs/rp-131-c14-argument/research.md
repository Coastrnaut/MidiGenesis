# Research: Argument node C14

- **Decision**: Final wording base = current `revised_claim` in `lit/C14.json`, condensed to one or two sentences:
  with few, genuinely conflicting objectives, nondominated selection with diversity maintenance can keep trade-offs
  that one fixed weighted-sum score discards; in the paper's own pools (X7) objectives conflicted weakly and dominance
  discriminated little. **Rationale**: round-2 review requires the X7 statement. **Alternatives**: original
  unconditional claim (rejected: contradicted by X7 and the many-objective result).
- **Decision**: Warrant chain: R1 (objectives can conflict) -> R2 (a nondominated set keeps alternatives a single
  weighted sum cannot reach) -> R3 (per-region elites keep them distinct) -> R4 (unknown values must be handled
  explicitly or dominance is distorted). **Rationale**: R1 is the premise R2 needs; R3 and R4 are conditions for the
  set to be useful and correct.
- **Decision**: Counterargument = `counterarguments.md` C14 entry (bears on R1, R2, R3; music evidence via X7). Response:
  concede many-objective degeneration (Allmendinger et al.) and X7; concede that weight sweeps or Chebyshev scores
  recover trade-offs (Xin et al., Golovin and Zhang, if merged, marked unreviewed); rebut by scope: the claim is about
  one fixed weighted sum, which is what X7's composite was. **Alternatives**: Allmendinger alone (narrower).
- **Decision**: Experiments = X7 only (RQ14), with 8 of 10 ND, 0.68 vs 0.70 (P = 0.15), median |rho| <= 0.22, tau 0.42,
  composite weights never varied, no music-quality result. **Rationale**: `experiments.md` ties no other X to C14.
- **Decision**: Edges: depends on C13 (objectives are diagnostic metrics); qualifies C06 (selection step of bounded
  revision); consumes C05 outputs (tool metrics); P5 member with C19. **Rationale**: `argument-map.md` dependency list.
- **Decision**: Format as in C01/C03/C05 nodes: `## C14`, bold field labels, one paragraph each.
