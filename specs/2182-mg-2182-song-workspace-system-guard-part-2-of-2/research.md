# Research: MG-2182

## R1 - What does a confirmation cover today? (AC-1)

- `acceptSelection(person, preview, confirmedHash, label)` (src/orchestration/selective_acceptance.cpp:210-216) refuses
  `cand.partial.preview` when `confirmedHash` differs from `preview.previewHash` or the preview's result no longer has
  that hash. Both studio callers pass `preview_->previewHash` itself (candidate_decisions_panel.cpp:465,
  compare_dock.cpp:396), so a fresh preview made after the selection changed is accepted with its own hash: the person's
  confirmation of the earlier selection is never compared.
- Decision: a `PartialConfirmation { previewHash, selectionKey }` taken from the preview the person saw
  (`confirmPreview`), and an overload that refuses `cand.partial.selection_changed` when `selectionKey(preview.selection)`
  differs, then applies the existing hash check. `selectionKey` is canonical: tracks sorted and de-duplicated (empty =
  every track), `from-to`, chords and sections flags, e.g. `tracks=3,7;bars=5-8;chords=0;sections=0`.
- Rationale: smallest change that makes the confirmation name its selection; any difference (larger or smaller) voids
  it (clarification 1). The old overload is kept so the CLI, MCP and tests that accept a hash keep working.
- Alternatives: putting the selection into the preview hash (rejected: the preview hash is the envelope hash of the
  result and is used by MG-2882 and stored decisions); refusing in the GUI only (rejected: the core must hold the rule).

## R2 - Is the timing lock already there? (AC-2)

- Yes: MG-1559 region locks, aspect "time" (include/midigenesis/core/region_locks.h:42-44): start and length protected,
  additions and removals refused; velocity, pitch and articulation allowed; time locks protect notes only, so controller
  events are never protected by a time lock. Checked by tests/core_standalone/region_lock_aspects_check.cpp (velocity,
  pitch, articulation, move, resize, add, remove) as `backlog.cap_0192.ac06_time_and_edit_locks`.
- Gap: no controller case and no song-folder commit case. Decision: a new program adds velocity, articulation and a
  controller value change (accepted) and move and resize (refused) through `regionLockViolations` and through a
  `DocumentBridge` commit on a temporary song folder (`ws.service.locked`, message from `describeLockViolations` naming
  "time lock" and the reason). No product code.
- Song kinds: song folders and every versioned path use the shared check; classic .mgproj roll hand edits skip region
  locks until MG-3928 (its classic roll matrix) and MG-3931 (one central check); not planned here.

## R3 - Is the whole song checked after a merge? (AC-3)

- Yes since MG-745: `semanticFindings(staged)` (include/midigenesis/workspace/merge_conflicts.h) lists register
  collisions, parallel fifths, parallel octaves and chord-fit drops that `staged.merge.proposed` has and `staged.current`
  does not; `commitMerge` refuses `ws.merge.semantic` unless `acceptSemantic`, and records the accepted keys
  (tests/workspace/semantic_merge/semantic_merge_check.cpp, semantic_merge_approval_check.cpp). Its fixtures change one
  side only.
- Decision: a write-skew check: base = a melody; target adds part A, incoming adds part B, pitched so A and B move in
  parallel fifths over two chord changes while melody-A, melody-B and each side against the base have no finding. Assert
  each side alone has zero findings (mergeEnvelopes(base, base, side)), the merge has exactly one parallel_fifths finding
  naming A and B, a commit without approval is refused with nothing written, and with approval one version is stored
  whose scope names the key. Planted failure: comparing per side only (findings of each side against the base) gives zero.
- Alternative: adding the minor-second line clash as a kind (rejected here: changes MG-745's contract; ruling item).

## R4 - Where do objective names enter the loops? (AC-4)

- Revision specialist: `cs.objectives` (revision_specialist.cpp:64-70) are refused only when `findMetricSpec` fails
  (`orch.revision.bad_request`, "not registered"). No screen value is a registered metric today, so a screen name is
  refused for the wrong reason, and a future registration would let it through.
- Autonomous loop: objective metric ids are fixed (`loopObjectiveMetricIds`); the person-supplied names are the located
  constraints' kinds, refused for seam guards in `validateLoopOptions` (autonomy_loop.cpp:349-351, code
  `orch.auto.loop.options`).
- Screen values: the near-literal screen report (`max_overlap`, `overlap`, `weighted_overlap`, `baseline`,
  analysis/originality_screen.h, src/analysis/originality_screen.cpp:386-467) and the reference guard report
  (analysis/reference_guard.h). Registered within-song measures `form.self_similarity_mean`, `rhythm.pattern_similarity`,
  `texture.*_overlap` and the counterpoint check `cp.similar_run` are not screens.
- Decision: `isSimilarityScreenMeasure(id)`: true for ids starting `originality.`, `screen.`, `reference_guard.` and for
  the bare report fields `max_overlap` and `weighted_overlap`; false otherwise (the shared list, FR-007). The revision
  specialist checks it first (`orch.revision.screen_objective`, "objective '<id>' is a similarity screen; screens are
  guards against copying and are never optimised"); the loop adds the same sentence for a located kind.
- Planted failure: removing the screen check turns the revision refusal into `orch.revision.bad_request`, which the test
  rejects; registering a fake screen-named metric in the test is not possible (the registry is fixed), so the code check
  is the proof.
