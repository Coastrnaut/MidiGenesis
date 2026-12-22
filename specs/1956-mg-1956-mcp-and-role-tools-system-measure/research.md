# Research: MG-1956

## R1 Domain source
- Decision: the `inputSchema` of each `ai::ClientTool` the role bridge returns (the strict role projection).
- Rationale: the spec says "as a role is offered it"; that projection is what a model can send.
- Alternatives: the full registry schema (would vary parameters the role never sees).

## R2 Seeded points
- Decision: SplitMix64 seeded by FNV-1a of `seed|tool|parameter`; uniform in [min,max]; redraw duplicates up to 1,000
  times.
- Rationale: portable, identical on all compilers (std distributions are not).

## R3 Pairwise covering design
- Decision: deterministic greedy (AETG-like without randomness): start with every uncovered pair list; each new row is
  built parameter by parameter, choosing the value that covers the most uncovered pairs with already chosen values,
  ties to the lowest index; the first parameter's value is taken from the first uncovered pair. Repeat until no pair is
  uncovered. Size is reported.
- Rationale: simple, deterministic, always terminates (each row covers at least one new pair).
- Alternatives: orthogonal arrays (need prime-power sizes), IPOG (more code).

## R4 Kinds
- boolean: {false,true}; enum: every listed value; integer with min and max; number with min and max; `multipleOf`
  gives the step; an integer named `seed` is a seed parameter; string/array/object without enum are not covered.
- A parameter with no bounds (integer or number) is not covered (unbounded; never claimed).

## R5 Blocked on research
- The registered 9c matcher (q9-rule-v2 sections 3-6) and the frozen reference list R (`q9-reference-list.json`) are
  not in the repository. Ask: research to supply R (with its hash) and confirm the 9c rule text frozen for
  implementation, so a follow-up id can build the matcher and plug it in as the collision check.
