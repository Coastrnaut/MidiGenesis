# Research: Argument node C19

## R1. Final wording

- **Decision**: Start from the revised claim in `lit/C19.json`; keep the base sentence ("Provenance and similarity
  screening support auditable overlap-risk assessment, not proof of originality") and move the evidence-source
  limits (scientific-workflow provenance; dataset-level licensing audits; listening results about other systems) to
  qualifiers. At most about 40 words.
- **Rationale**: Field budget about 250 words; the qualifiers carry the limits.

## R2. Warrant

- **Decision**: "C19, because":
  - R1: provenance records let one trace how a result was derived and where two runs diverged (Miles et al.; Missier et
    al.; scientific workflows);
  - R2: similarity measures flag overlap with known material (Yin et al.; Malandrino et al.; Velardo et al.);
  - R3: licence metadata, where present and checked, traces where reference data came from and on what terms (Gebru et
    al.; Longpre et al.; Agnew et al.);
  - R4: novelty and value are distinct (Ritchie; Peeperkorn et al.; Madison and Schiolde), so a clean screen says
    nothing about quality.

  Jointly: R1 and R3 make the record auditable, R2 supplies the risk signal, and R2's lack of ground truth with R4
  blocks reading a clean screen as originality or merit.

## R3. Strongest counterargument

- **Decision**: counterarguments.md C19 lead entry (false assurance: originality is relative to the corpus searched,
  similarity lacks ground truth, infringement depends on distinctiveness and access). If true, it defeats any reading
  of R2 as proof, and it is the only entry that spans R2 and R4.
- **Response**: concession: the claim already disclaims proof; a clean screen is relative to the reference set and the
  detector; rebuttal of the residual: a screen reported with its reference set, detector and error is still an
  auditable risk signal, and R1 and R3 records do not depend on similarity. Merged validity evidence (Flexer;
  Daikoku et al.) may be named as provisional.
- **Alternatives considered**: "after-the-fact reconstruction fails on malformed records" (defeats only R1, answered by
  edit-time recording); "licence metadata is often wrong" (defeats only R3).

## R4. Bearing experiments

- **Decision**:
  - The preregistered "originality screening error rates (RQ19)" arm is deferred (no command-line entry point), and the
    preregistration excludes legal-originality and aesthetic endpoints; no X experiment measures screening.
  - X1: byte-identical regeneration in 72/72 (brief, seed) pairs and 60/60 MGL compiles for a fixed build, input and
    seed: an output can be regenerated from its recorded inputs (bears on R1's premise for MidiGenesis; one machine).
  - X4: stale, locked and invalid edits refused 80/80 per class with state unchanged; valid edits accepted: edits pass
    one validated path (bears on edit-time recording; it does not measure provenance completeness).
  - X5-X7 are not cited.
- **Rationale**: spec clarification; FR-006.

## R5. Edges

- **Decision**:
  - depends on C09 (versioned state is where edit-time provenance is kept); flagged for the lead;
  - related to C20 (traceable evidence and pinned artifacts; C19-R1 is the per-work counterpart); flagged;
  - parallel to C13 (both set what may not be concluded; confirmed by the map's "C13 and C19 set what may not be
    concluded"); relation "related to"; confirmed;
  - related to C18 (C18-R4's duplication screen with a measured detection floor is a within-album use of similarity
    screening); flagged.
- **Alternatives considered**: qualifies C01-C03 generation (a screen bounds what generated output may claim); dropped
  for the word budget unless room remains.
