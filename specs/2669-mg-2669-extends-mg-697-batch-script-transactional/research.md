# Research: MG-2669

## R1 What is "the pinned build"
- Decision: the header `build` object MG-697 writes (build provenance: compiler, version, source state); compared whole.
- Rationale: MG-697 already uses the same equality for `build_match`; one rule for the warning and the refusal.
- Alternatives: comparing only the version string (too weak: two builds of the same version can differ).

## R2 Refusal or outcome
- Decision: refuse (exit 7, nothing replayed).
- Rationale: a person who asks for the pin wants no comparison at all on another build; `studio.replay.start` is the
  precedent for "nothing was replayed".
- Alternatives: run and report `outcome: differs` (would execute lines and could leave drafts).

## R3 Opt-in
- Decision: flag only; MG-697 output unchanged without it (its goldens and checks stay valid).
