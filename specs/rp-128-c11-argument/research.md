# Research: Argument node C11 (RP-128)

## D1 Final wording
- **Decision**: "As a design rationale (no study evaluates such a layer), a provider-neutral layer that fixes a common
  task contract, checks capabilities per provider and pinned version, records per-call cost, and separates
  infrastructure and format failures from task failures makes local-versus-remote comparisons more interpretable,
  within pinned model versions."
- **Rationale**: Matches `lit/C11.json` revised_claim and the round-2 review ("still a design rationale, honest as
  worded"); limits move to qualifiers.
- **Alternatives**: Original wording "enables scoped comparison" (rejected: implies a tested capability).

## D2 Warrant
- **Decision**: "C11, because implementation choices outside the model change scores and relative standing (R1),
  declared features and model names do not fix served behaviour (R2), cost differs by orders of magnitude at similar
  accuracy and is invisible without records (R3), and infrastructure and format failures otherwise read as model
  quality (R4); each reason removes one named confound, so together they bound what a difference can be attributed to."

## D3 Strongest counterargument
- **Decision**: Register entry C11 (layer prompt/format choices, unequal feature support, provider accounting,
  nondeterminism, drift). It touches all four reasons.
- **Response**: Rebut by scoping (several prompt wordings and model-appropriate formats; pinned versions with dates;
  per-task normalisation, not per token; repeated runs; failure categories reported). Concede what scoping cannot
  remove: a single template is still a treatment, and the remote side's serving cannot be verified from the client
  (Gao et al. counted; Cai et al. only if counted by then).

## D4 Experiments
- No X experiment includes a provider or LLM (experiments.md Sec 1-2): X1-X7 do not test C11.
- X1 (72/72, 60/60, fixed build/input/seed, one machine) only as a precondition: the compile stage adds no run-to-run
  variance, so comparison variance sits in the planning stage.
- RQ11 matched Claude-versus-Qwen arm: blocked (needs a provider cap).
- P1a (Qwen 2/4 plans refused; Claude 2/2 accepted; one run per cell, different prompt versions): exploratory,
  unmatched; may be named once, never as a comparison result.

## D5 Edges (to confirm against current claim texts)
- C11 depends on C10: the offline/remote boundary defines which runs are local and which remote.
- C11 supports C04: "matched inference budgets" needs per-call cost records (R3).
- C11 supports C12: usage records are the input to budget reservation (check C12 text; else drop).
- C11 supports C20: pinned model versions and recorded failure categories are part of a reproducible instrument
  (check C20 text).
- C13 qualifies C11: cross-provider scores are diagnostics, not quality measures.
- The map's group edge "C10-C12 bound the cost of P3" is revised to the specific C04 edge (and C05/C06 dropped unless
  their text names cross-provider comparison).
