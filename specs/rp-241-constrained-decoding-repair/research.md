# Research notes (WIP, plan step): RP-241

Evidence gathered so far, for the implement step. Read-only sources; nothing built or run.

- Grammar-constrained bound: manuscript.md:735-745 and assertionoutline.md:22 already state that of 46 failed X8 cells,
  at most 4 (7 with enumerated names) could be prevented by grammar-constrained decoding; 37 were output-budget or
  tool-protocol failures. Source analysis: archive/review-wave2/pl.md:60-90 (pl-02).
- Provider schema-subset check: the product already has one (`checkProviderSchema`, src/ai/structured.cpp:185-310;
  limits include/midigenesis/ai/structured.h:42-43). A static count of docs/mgl/mgl-1.schema.json shows keywords that
  checker refuses: oneOf (3), minimum/maximum, minLength (3), maxLength (4), and 65 optional properties (limit 24),
  plus 83 $ref and lookahead patterns. So MGL's JSON schema does not fit the product's provider subset as is.
- Product repair turn: src/ai/structured.cpp:393-401 sends the rejected reply excerpt, the reason and a hint
  (answers pl.md question 4 for the structured path). Plan path: one repair turn (src/cli/studio_song.cpp:432-493).
- Engine preconditions: not checked at validation (src/mgl/semantic.cpp); MG-636 adds measured limits and an announced
  fallback with a hint (include/midigenesis/generators/engine_limits.h; src/mgl/compiler.cpp:415-431). The ask to
  validate preconditions is already routed (closing-tally e5-trace: PG-34 / FC-096, MG-636).
- Recorded RC1 offline results (C:/GIT/MidiGenesis-out/rc1/offline):
  - E29-r2: primary not estimable (seed-sensitivity census k = 0 < 5); repair-vs-resample secondary: 48 cases, all
    brief.key by_construction, 0 restored by repair and 0 by resample, McNemar p = 1 (E-29/repair-vs-resample.json).
  - E50-r2: hint minus locator one-turn repair success 0.036 [0, 0.107], p_raw 0.042 (mechanical repairer, mock
    provider); fix minus hint 0.013 [0, 0.063] p 0.15; locator minus code 0.024 p 0.079.
  - E11-r2: census, estimate 0 pools where rankers' top picks differ in pass value (selfcheck flag is the §173 tool
    rule mismatch; result stands).
  - E10-r2: campaign minus random search exploit share 0 [0, 0], null.
  - E47-r2: deterministic critic recall above random locator 0.102 [0.067, 0.144]. E48-r2: checker recall 1.
  - E05-r2: validator false-pass rate 0 [0, 0.0064].
  - E56/E57/E58-r2: not estimable; MG-286/375/642 raw records lost (deviation 23), so repair logs cannot be re-read.
- Manuscript: 1193-1202 (C06: located repair vs equal-budget resample untested; E29 held), 1252-1257, 1676 (CS-5
  located repair vs resampling: separate paid study rejected).
- Paid follow-up: small-experiments slate v1 (docs/lab/claude-code-arm/small-experiments-slate-v1.md:26, :56): A1
  "one repair turn vs validator tool loop", owner-approved cap 25 USD from Jan 1 funding. No resample or self-critique
  arm is in it -> owner question candidate.
- Synthetic critic-guided vs random: docs/lab/reference/evolution/mutation-catalog.md:185-190 (3 wins / 5 losses, no
  test); E10-r2 is the recorded random-search comparison.

## Reads added in the implement step (T002)

- Ledger on main: MG-682 pass (located repair and resample strategies), MG-751 pass, MG-636 pass, MG-782 pending
  (E11), MG-817 pending (it is E63, so the c335 row's MG-817 anchor is a mis-anchor), MG-1101 pending.
- E06-r2: false refusal of lock-adjacent proposals 0, support. E60-r2: stale non-conflicting refusal rate 1, support.
  E32-r2: not run (analysis error). E29-r2 stop-rules.json: D vs fixed-8 stop non-inferior (0.0, margin -0.05,
  n 240); rerun census 24 of 24 reproduced.
- mgl-diagnostic-quality.md (MG-735): 3575 seed variants and 30 invalid-mode cases; code 3000/3000, locator
  2900/2925; 'Unregistered codes observed: None' (lines 285-290). Not cited in manuscript.md.
- manuscript.md:297 cites 126 constructs (101/9/16); :133 and :142 the same-pitch overlaps; :735-745 the 46 failed
  cells and the 4 (7) bound.
- b85r6/part-3.md:18 records the 126-construct and overlap facts as established.

## Earlier note: remaining to read (now done)

stats.json rows done; still to spot-check: opportunities-a.md:115-152 (A-03, MG-817 anchor), b84-b70-fix-log.md,
C20.json:1516-1890, argument-nodes C05/C06, eng rows 33-37 sources, literature rows 10-18. Ledger statuses of
MG-817/682/782 (the ledger read script needs the right top-level key).
