# R8F20 planning note: audition, alternatives and offline inspiration (slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no builds or test runs. Branch `round8/plan-g1-census`, input
revision `e2e2415c6`. Test names below come from the F05 census (`census/test-census.csv`).

## 1. Scope

Plan handle R8F20 (§6), the reuse matrix row "variant_jobs, compare_dock, candidate_decisions_panel, ab_audition,
FluidSynth" (§3.2), POP-01..03 and POP-06 (§3.3), creative metrics (§4.2). Phase 2B/2C. Entry: F14 seam, F19 early
recipe, F17 for the full song. Rule: audit and extend; no new alternative engine, no second preview engine.

Acceptance references:
- **R8F20-AC01** First offline song (human task where applicable): clean install, no key, no network; compose and
  audition a short sketch; transport spy detects any call.
- **R8F20-AC02** Diversity: several seeds/variants of one brief; canonical events compared; duplicates collapsed or
  marked; metadata-only differences not counted.
- **R8F20-AC03** Aligned audition (human task where applicable): two variants at the same selected bar; switch and
  stop; common origin, no stuck note; cancel clears preview.
- **R8F20-AC04** Reject all: shared with R8F14-AC04; own assertion: accepted song exact; crash during preview recovers.
- **R8F20-AC05** AI refusal: unavailable provider or denied consent; explicit offline choice; reason shown, no silent
  retry; mock proves zero transport.
- **R8F20-AC06** Latency: same host, generation/render/preview timed apart; no duplicate/corrupt result for speed.

Exit (§6): offline no outbound, actual distinct playable alternatives, duplicate handling, no accepted-state mutation
before accept, playback/cancel/recovery, first-song target measured, actual feedback or "not evaluated".

## 2. Current facts (file:line at e2e2415c6)

- **Variant jobs.** `src/orchestration/variant_jobs.cpp` (609 lines): `VariantJobService::request` :389, `next` :483,
  `finish` :538, `run` :593, `cancelRemaining` :475, `writeNotRun` :459. `nativeVariantGenerator` :330-356 copies the
  base score, calls `edit::regenerateRegion` with only the seed changed, and stores a `patchBetween` note patch
  (requests 0, tokens 0). **No duplicate or distinctness check** exists in variant_jobs.cpp or candidate_store.cpp
  (no match for duplicate/identical). Two seeds that give the same notes become two candidates. This is the AC02 gap.
- **Candidates and decisions.** `src/orchestration/candidate_store.cpp` (339 lines);
  `src/gui/candidate_decisions_panel.cpp`: accept "exactly the previewed part" (:118-120), reject keeps the music and
  can be withdrawn (:121-126, MG-509 disposition :198), selection change invalidates the preview (:170). Accept-only-
  what-was-previewed already exists; AC04 must prove it at the service layer, not only the widget.
- **A/B audition.** `src/export/ab_audition.cpp` (80 lines): `prepareAbPair` :25 aligns channel/program/mute/solo/
  volume/pan to A and lists each alignment (:39-49); `planAbSwitch` :69 keeps the position and reports bar/beat (:75).
  Controller and panel: `src/gui/ab_audition_controller.cpp` (205), `src/gui/ab_audition_panel.cpp`. Compare dock:
  `src/gui/compare_dock.cpp` (160). Transport: `src/core/transport.cpp`, `include/midigenesis/qt/transport.h`,
  `include/midigenesis/qt/transport_counters.h` (the counter a no-send spy can read).
- **Start and quick start.** `src/composer/quickstart.cpp` (330): draft text/parse (:95, :106) carries a provider
  reference (:100, :131); folder name and location checks (:137, :153). `src/gui/start_screen.cpp` (342).
  Owner amendment 2026-12-01 (CLAUDE.md): AI is offered first; offline fallback always announced.
- **Existing tests (keep, map):** core.variant_jobs, core.variant_ranking, core.ab_audition, core.candidate_store,
  core.candidate_rejection_standalone, core.candidate_branch_promotion_standalone, core.compare_sync,
  core.timeline_compare, core.transport_standalone, core.offline_fallback, core.shell_first_run,
  core.shell_start_screen, release.offline_pre_acceptance, release.offline_smoke, ux.studio2_first_song,
  test_variant_generation_panel, test_candidate_decisions_panel, test_ab_audition, test_loop_region_audition,
  test_offline_fallback_panel, test_quick_start_wizard, test_start_screen, test_transport_service,
  test_transport_state, test_crash_after_candidate, test_composer_journey, test_qnam_no_resend.

## 3. Proposed design

Smallest changes on top of what exists:

1. **Distinctness (AC02).** A Qt-free function in orchestration: canonical note events of the changed region (track,
   pitch, start tick, end tick, velocity, channel; sorted multiset) hashed per candidate. `finish` records the hash;
   a candidate equal to an earlier one in the same job is stored as `duplicate_of <id>` (kept, not counted toward the
   requested number, shown as "same notes as take N"). Metadata (name, seed, provider) never enters the hash. Default:
   mark, do not drop (all attempts stay visible). Optional bounded retry with the next seed, counted and shown, never
   hidden; default off.
2. **Factual difference.** Reuse `patchBetween` and compare_dock: show per take "N notes changed in bars a-b, tracks
   x". No similarity score.
3. **Aligned audition (AC03).** Extend `planAbSwitch` to start both sides from the same selected bar (common origin in
   ticks) and send all-notes-off on switch and stop. Test with a fake output that records note on/off pairs; any
   unmatched note-on after stop fails.
4. **Reject all / no mutation before accept (AC04).** Service-level check: after N takes and reject-all, the head
   revision hash equals the pre-job hash. Crash during preview: reuse test_crash_after_candidate pattern; restart
   recovers the job as `not_run`/kept candidates, head unchanged.
5. **AI refusal (AC05).** No new UI: verify start-screen and variant paths with provider unavailable and consent
   denied: visible reason, explicit "continue offline" choice, transport counter stays zero, no second provider tried.
   Shared with F39's no-send boundary (F39 owns consent code; F20 only adds the journey assertions).
6. **First offline song and latency (AC01, AC06).** Pop recipe from F19 on a clean profile with networking blocked
   (existing offline probe, release.offline_pre_acceptance pattern). Time generation, render and preview apart,
   using the F06 sample manifest; only in released quiet windows. The 60 s first-sketch figure is a target to measure,
   not a claim. Human task (owner) recorded or "not evaluated".

## 4. File ownership

F20 owns: `src/orchestration/variant_jobs.cpp` except `nativeVariantGenerator` (F14 owns it, per the F14 note on
`round8/plan-g3-f19` §4), `include/midigenesis/orchestration/variant_jobs.h`, `src/orchestration/candidate_store.cpp`,
`src/export/ab_audition.cpp` + header, `src/gui/{ab_audition_controller,ab_audition_panel,compare_dock,
candidate_decisions_panel,variant_generation_panel}.*`, new `tests/core_standalone/variant_distinct_check.cpp`,
`tests/core_standalone/audition_align_check.cpp`, and journey assertions added to existing tests listed above.
Reads only: `src/generators/edit.cpp` (F14), F19 `recipes.h`, consent/transport counters (F39), `src/composer/
quickstart.cpp` and `src/gui/start_screen.cpp` (read; a change there goes through F23, which owns UI flow).
Not touched: generators, export pack (F11/F22), privacy/consent (F10/F39), CMake/presets (F27).

## 5. Predecessors

F14 (scoped regeneration safety, the variant generator seam), F19 initial recipe interface (pop), F06 baseline
(current variant outputs for parity), F39 no-send boundary for AC05, F17 only for full-song alternatives. F46 kit for
repeatable diversity runs on the dev panel.

## 6. Independent oracle and tests

- AC02: hand-built compositions where two seeds give identical notes, notes equal but metadata different, and one
  pitch different; expected duplicate flags written by a reviewer. Event extraction through the independent SMF reader
  (`tests/oracles/fileformat/smf.cpp`) on exported takes, not through mg_core's own patch.
- AC03: recording fake MIDI output; expected on/off pairing computed by hand.
- AC04: head revision hash before/after; crash via the existing crash-test process pattern.
- AC05: transport counter and offline probe; planted call must fail the test.
- AC01/AC06: human task log and timing samples, or "not evaluated" / "not measured".

## 7. Risks

- Most diversity comes from seeds through one generator: many takes may be near duplicates. Mark them honestly;
  real diversity work belongs to F18/F19 recipes, not to F20.
- UI changes collide with F23 (accessibility, progressive controls): keep F20 to service logic and existing panels.
- Timing claims without a quiet window: report "not measured".

## 8. Open questions (recommended default)

1. Duplicates: mark or drop? Default: mark and keep, not counted toward the requested number.
2. Auto-retry on duplicate? Default: off; a visible "try another seed" action instead.
3. Near-duplicates (one note differs)? Default: report the factual difference only; no threshold.

## 9. Proposed grouping

- **F20-A (Qt-free):** distinctness hash and duplicate marking, reject-all/no-mutation service check, aligned switch
  plan (AC02, AC04, AC03 core logic).
- **F20-B (studio):** panels show duplicates and factual difference, stop/cancel all-notes-off in the controller,
  AI refusal journey assertions (AC03 UI, AC05).
- **F20-C (qualification):** first offline song and latency on the pop slice, human task or "not evaluated" (AC01,
  AC06); runs with F41 preliminary qualification.
