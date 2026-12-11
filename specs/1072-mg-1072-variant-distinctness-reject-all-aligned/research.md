# Research: MG-1072 variant distinctness, reject-all and aligned switch plan

## R1 Canonical form of the distinctness key

- **Decision**: sorted text lines (notes `n|track|ch|start|dur|pitch|vel`, tempo `t|tick|micros`, meter
  `m|bar|num/den`), SHA-256 hex, prefix `ev1:`.
- **Rationale**: sorting makes the order of events inside one tick irrelevant (spec FR-001); text lines are readable in
  the event report and stable across platforms; the version prefix allows a later canonical form without ambiguity.
- **Alternatives**: the MG-363 candidate hash (covers metadata and note ids, so metadata-only differences would count as
  distinct, failing AC02's negative); an SMF byte hash (depends on writer order and running status; program and volume
  are aligned separately by the A/B pair); a similarity measure such as the autonomy selection Jaccard guard (answers "how
  similar", not "same events").

## R2 Track identity

- **Decision**: stable track id for candidates of one song; track order for free compositions (recipe compose).
- **Rationale**: candidates keep the base's track ids, so a renamed track is the same track; recipe compositions have
  freshly allocated ids per run, so only their order is comparable.

## R3 Scope of the key for variants

- **Decision**: the variant work's ingestion scope (scope tracks, task bars by note onset); tempo and meter whole.
- **Rationale**: variants only change their scope; material outside it is the shared base and would make every key
  depend on it equally. Notes are assigned to a bar by onset (the MG-1059 crossing-note policy decides changes, not this
  key).

## R4 Duplicate handling: mark versus collapse

- **Decision**: mark (keep stored, `distinctAs` = earliest index) and count once.
- **Rationale**: material is never discarded silently (Studio 2.0 rules); the person can still inspect it; the
  master plan allows "collapsed or marked".

## R5 Reject-all atomicity and status source

- **Decision**: one write transaction with one MG-509 `candidate.rejected` event per candidate; statuses from the MG-497
  browser (patch decisions) plus MG-509 dispositions.
- **Rationale**: reuses the existing record so reinstate, the browser and cleanup see the rejections unchanged; a single
  commit gives all-or-none (store `failNextCommitForTest` proves it).
- **Alternatives**: calling `rejectCandidate` in a loop (partial state after a failure, fails FR-009); a new event kind
  (every reader would need a change).

## R6 Aligned origin and releases

- **Decision**: origin = the selected bar's first tick in each variant's own time map; releases = notes sounding at the
  switch/stop tick whose onset is at or after the origin; stop adds all-notes-off (CC123) on every channel used.
- **Rationale**: matches MG-500's same-tick rule; notes before the origin are never started (FR-014), so they cannot
  sound; all-notes-off covers any device-held note the plan cannot see.
