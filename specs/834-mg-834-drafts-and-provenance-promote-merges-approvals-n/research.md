# Research: MG-834 (R6-258)

## R1 Promotion merge (F5-07)

- Decision: `promoteDraft` stages `ws::stageMerge(main, draft head)` (MG-384); fast forward (merge base == main head)
  commits the draft envelope exactly; otherwise it commits `StagedMerge::proposed` or refuses with `ws.merge.conflicts`
  listing the conflicts. The commit keeps kind merge, the draft head as second parent and the promote decision.
- Rationale: one merge engine for the studio, `midigenesis_ws promote` and Edit > Merge from branch (FR-001). The
  fast-forward path keeps the earlier exact behaviour (FR-004), including plan changes the shared merge would report as
  plan conflicts. `stagePromotion` itself cannot be used: `verifyCandidate` requires an assistant-authored head, and a
  draft head may be the person's own edit.
- Alternatives: refuse whenever main moved (loses the merge the audit asks for); a replace with a warning dialog (still
  loses work if confirmed).

## R2 Approval author (F5-08)

- Decision: `ProposalAuthor` on `SessionProposal`, set per proposal from what produced its content (lead plan from its
  provenance; tool-loop propose-tool proposals from the step's provenance; all other role proposals offline engine;
  caller submissions person). The GUI maps it with a Qt-free helper to the recorded `ws::ProviderRef`.
- Evidence: theorist, specialist (MG-614 native candidates are generated with `offline.provider = nullptr`), transition
  and revision proposals are built by offline engines; the provider writes commentary only
  (src/orchestration/specialist_stage.cpp:401-411, coordinator.cpp `offline(ctx)` for transition and revision).
- Alternatives: role-level provenance (the audit's first suggestion) would credit offline-computed chord revisions to
  the provider whenever its commentary was used; rejected as dishonest provenance (constitution VII).

## R3 Compose rounds (F5-09)

- Measured (slot build, MG834_DEBUG temporary trace, removed before commit): on `compose --rounds 2 --seed 7` every
  round's four most severe bar findings were skipped with "track 'drums' has no planned engine in section 'climax'".
  Root cause: the composed draft is saved with `envelopeFromScore` (no MGL plan), and the durable critique loop uses the
  base envelope's plan, so the revision specialist finds no planned engine for any track and every round stops at
  `no_candidate` (`orch.revision.infeasible`).
- Decision: the full-song workflow passes the loop a regeneration plan: `mgl::decompile(final draft)` (time map, key,
  sections, harmony) with each track's recorded engine set and the exact-note directives removed (the plan only drives
  `regenerate_phrase` windows; the score stays the draft). The revision specialist matches the score section to a plan
  section by name, else by identical bars (decompiled plans rename repeated labels such as two `climax` sections), and
  reads the engine of that plan section.
- Result with the fix: `--rounds 2 --seed 7` -> review stage jobs 2, kept 2, draft branch `critique/study-review/r2-8`,
  stop `max_rounds`; `--rounds 3 --preset pop --seed 1|2|3` -> rounds stop at `no_candidate` with the detail "no variant
  reduced a finding..." (genuinely infeasible: the candidates do not reduce the deviation), which the output now prints
  with the findings count and rounds run.
- Reporting: `FullSongReport` gains `critiqueDetail` (stop detail plus "(<n> findings left)" from the stop record) and
  `roundsRun`; JSON keys `critique_detail`, `rounds_run`; text "<rounds run> of <N> rounds ran".
- Alternatives: storing the plan in the composed envelope (changes stored hashes of every compose stage); widening the
  revision guards (changes MG-217 semantics).
