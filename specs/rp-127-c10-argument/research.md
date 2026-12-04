# Research: Argument node C10

## R1. Final wording

- **Decision**: Start from the revised claim in `lit/C10.json` and shorten it to one sentence of about 40 words or
  fewer. Draft: "Explicit offline and remote execution boundaries can reduce unnecessary network disclosure by design
  (fewer requests, smaller payloads, fewer destinations, less retained text), chiefly to non-provider parties and on
  declined or offline runs." The "no measured reduction, no guarantee, accepted provider" limits move to qualifiers.
- **Rationale**: Field budget about 250 words; the qualifiers carry the limits.

## R2. Warrant

- **Decision**: "C10, because":
  - R1: work processed locally sends nothing to a remote operator, while networked LLM apps pass user data to
    operators (PAPILLON measures the hybrid case);
  - R2: minimization limits what a recipient learns, and real LLM prompts often carry task-unnecessary detail (Ngong,
    LLM-judged 25.2%);
  - R3: default-deny destinations and data-flow policies block exfiltration paths LLM apps expose (Progent, preprint,
    tool-call policies);
  - R4: transcripts often contain sensitive material (three methods), so opt-in retention avoids a default store.

  Jointly they cover the four disclosure channels a boundary can cut: whether a request is made, what it carries,
  where it can go, and what is kept afterwards.

## R3. Strongest counterargument

- **Decision**: counterarguments.md C10 lead entry, "disclosure is driven mainly by what is sent to an accepted
  provider, not by architecture". If true, it defeats R1-R3 for consented runs (the most reasons of any entry).
- **Concession**: after consent the plan reaches the provider under its retention; local models are weaker (PAPILLON:
  quality 88.2 → 77.2 with redaction), which can push users to cloud providers.
- **Rebuttal**: the boundaries still cut disclosure to non-provider parties (R3) and on declined or offline runs (R1),
  minimization bounds what even the accepted provider receives (R2), and opt-in retention limits what is kept locally
  (R4).
- **Alternatives considered**: "policies cannot stop manipulation within allowed flows" (defeats only R3); "local
  serving can itself be exposed" (RP-074 contrary; defeats only part of R1 and is answered by loopback binding).

## R4. Bearing experiments

- **Decision**:
  - None of X1-X7 measures network disclosure; the preregistered RQ10 network-boundary traffic-capture arm is deferred
    (`preregistration.json`).
  - X1-X7 all ran with no network and no provider; all 1,096 logged CLI commands (X1-X3, X5-X7) exited 0 (experiments.md Setup). This
    shows only that the substrate's tasks complete offline (feasibility for R1's premise), not that disclosure fell.
  - Exploratory provider logs (P1a etc.) are not cited.
- **Rationale**: spec clarification; FR-006, FR-013.

## R5. Edges

- **Decision**:
  - qualifies C04, C05, C06 (P3 provider use): the boundary bounds what collaboration discloses; confirmed by the map's
    "C10-C12 bound the cost of P3";
  - depends on C11: the provider-neutral layer is where local vs remote is chosen per role; flagged for the lead;
  - related to C12: bounded calls also mean fewer requests; complementary, not dependent; flagged;
  - qualifies C09: R4's opt-in transcripts limit what versioned persistence keeps; flagged, then reciprocated (2026-12-03: C09 Edges list "qualified by C10 (opt-in transcripts)").
- **Alternatives considered**: C20 (open instrument works offline); dropped for the word budget unless room remains.
