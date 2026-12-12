# Research: RP-240 plan-then-compile versus direct notes

## 1. Evidence read (2026-12-12)

- **No direct-notes arm exists.** The comparative bench has four real arms, all writing MGL plans:
  `local-llm`, `local-llm-tools`, `claude-direct-mgl`, `claude-tools` (src/evolution/comparative_benchmark.cpp:411-417 (origin/main)).
  "claude-direct-mgl" is a direct plan, not direct notes. MGL can carry literal notes through
  `PATCH ... { NOTE pitch AT pos LENGTH dur }` (docs/mgl/grammar.md:257, :275), so a direct-notes arm needs no new
  language, only a new arm mode that forbids engine statements.
- **No recorded run compares plan with direct notes.** C01 node: X8 has "no direct-notes arm"
  (docs/lab/paper/argument-nodes/C01.md, Experiments line). X8 measure 5 (plan + engines vs parser-only) is
  not_estimable (docs/lab/paper/exp/x8-results.md:37-40).
- **E02 (RC1, recorded):** `C:/GIT/MidiGenesis-out/rc1/offline/E02-r2/E-02/result.md`: full plan minus flat plan
  (section layer stripped), stratum S3 (24 briefs, agent-written plans), notes-only form adherence: estimate 0.5,
  interval [0.25, 0.5], raw p 6.10e-05, outcome support, selfcheck pass. S1/S2 (recorded Claude/Qwen plans)
  not_estimable: recorded MG-286 sources absent. RC1 is exploratory (owner 2026-12-09).
- **Paper text E02 contradicts:** C02 node "No X compares plan-driven with flat generation"
  (argument-nodes/C02.md, Experiments line, about line 18) and "plan-versus-flat generation is untested" (C02.md
  R1 must-answer, about line 33); manuscript "no ablation holds the plan fixed" (docs/lab/paper/manuscript.md:1242 (origin/main));
  candidate-studies RQ02 "Test: Flat vs hierarchical plan" still open (docs/lab/paper/candidate-studies.md:990).
- **E57/E56/E58 (LLM plan + engines vs parser-only; recorded-plan re-analysis):** not_estimable, "recorded sources
  absent (14)" (rc1/offline/E57-r2/E-57/result.md). Cause: the frozen source list names only the lost MG-286 paths and
  the run-of-record path has no sources option (rc1-corpus-entries-ruling-draft.md §1.1-1.2). Option (c), a regenerated
  list or pass-through, was deferred to the next cycle (same file §5-6). The regenerated corpus exists
  (`C:/GIT/MidiGenesis-out/x38/MG-286/regen-*`). The cycle-8 plan has "explicit research inputs: remove implicit docs
  defaults (corpus attributes...)" (docs/lab/engineering/rounds/round8/ledger-append.json:584 on main), so no new ask.
- **E29 (repair vs resample secondary):** not_estimable, seed-sensitivity census k = 0 < 5
  (rc1/offline/E29-r2/E-29/result.md).
- **E42 (offline parser brief-to-target extraction):** support, explicit-field agreement 0.9708 [0.929, 1]
  (rc1/offline/E42-r2/E-42/result.md). Parser only; LLM extraction unmeasured.
- **E06 (edit contracts):** adjacent false-refusal 0 [0, 0.0126], n 300, support (rc1/offline/E06-r2/E-06/result.md).
  Bounded region edits keep outside material by construction (include/midigenesis/generators/edit.h:107,
  pipeline.h:132). No LLM revision arm compares edit formats; `studio smf diff --what notes` reports note diffs but has
  no target-region option (src/cli/studio/studio_music_inputs.cpp:548-563 on main).
- **Cell substreams:** compiler keys each cell by `mgl/<track>/<section>` (src/mgl/compiler.cpp:415 on main);
  manuscript states cell-edit locality is untested and renaming changes notes (manuscript.md:304-305 (origin/main)).
- **Supplement price:** one-shot `claude-direct-mgl` with 1 repair about 0.165 USD per cell
  (docs/lab/research-review-audit/rc1-supplement-spend-plan.md:46).

## 2. Matched comparison design (offline design; runs need the owner)

- **Arms (same model per contrast):** P = MGL plan compiled by engines (existing arm); N = direct notes (MGL PATCH
  NOTE only, no engine statements; needs ask A); N+C = N with the same lint and verifiers plus best-of-k rerank;
  P+C = P with the same best-of-k. Optional format arms (owner Q-B): D = free draft then encode to MGL; S = staged brief
  (target list first, then plan).
- **Unit:** brief x seed. **Prompts:** 12 development (tuning) prompts x 2 seeds; never holdout or study briefs.
- **Matched budget:** same calls per unit (32 samples drawn, 1 repair turn each; best-of-8 is read from the first 8,
  best-of-32 from all, as RP-333's acceptance asks for k = 8 and 32), same checks, same repair allowance; tokens
  reported, not matched.
- **Primary:** per-field explicit adherence on realised notes (validity, metre and bar-duration bookkeeping, bar
  count, key, tempo), scored by `studio adherence` with notes-only key evidence. Brief-to-target extraction scored
  separately from compile behaviour (parse, name, range, compile failures kept apart).
- **Secondaries:** off-target fields by equivalence; best-of-k curve at k = 1, 8, 32; empty-plan and shuffled-brief
  controls (as in E57).
- **Cost:** local Qwen arms 0 USD. Claude: 24 units x 2 routes x 32 samples x about 0.165 USD = about 253 USD (about
  63 USD if the owner caps it at k = 8 only, which then misses RP-333's k = 32 reading).
- **Revision contrast (owner Q-C, after ask C):** scoped edit primitives vs whole-section rewrite on the same edit
  requests; counts: mistargets that fail visibly, non-target bars changed (preservation diff), calls.

## 3. Proposed asks (new MG items)

- **A. Direct-notes bench arm.** File: src/evolution/comparative_benchmark.cpp:411-417 (origin/main). Change: add a DirectNotes arm
  mode (local and Claude) whose prompt asks for MGL PATCH NOTE statements only; engine statements are refused as
  off-arm; same validator, repairs and adherence scorers. Acceptance: offline test with a scripted reply lists the arm,
  admits a PATCH-only reply, refuses a reply with an engine statement with a named diagnostic, scores both arms with
  the same scorer; a scripted reply never counts as a real model.
- **B. Cell-locality test.** File: src/mgl/compiler.cpp:415. Change: a core test that edits one cell's statements
  and checks every other cell's notes are byte-identical, and one that records that renaming a section changes its
  notes. Acceptance: both tests pass on the release build; manuscript.md:304 can drop "untested".
- **C. Preservation diff by region.** File: src/cli/studio/studio_music_inputs.cpp:548-563 (`studio smf diff`).
  Change: `--target TRACK:BARS` reports changed notes outside the target, per bar. Acceptance: planted pair with an
  edit inside LEAD bars 3-4 reports 0 outside; planted pair that also changes bar 7 reports bar 7.

## 4. Owner questions

- **Q-A.** After ask A passes its gate, may research run the matched plan-vs-direct-notes study of §2 with local Qwen
  only (0 USD), or also a Claude arm with a cap of about 253 USD (k = 8 and 32) or about 63 USD (k = 8 only)?
- **Q-B.** May the same study add the draft-then-encode (D) and staged-brief (S) arms, under the Q-A answer?
- **Q-C.** After ask C lands, may research run the bounded-edit vs whole-rewrite revision study with local Qwen only,
  or also Claude under a cap set then?

## 5. Outcome per row (row number = line in RP-240.tsv after the header)

| Outcome | Rows |
|---|---|
| owner Q-A | 1, 2, 6, 7, 8, 9, 10, 13, 14, 16, 19, 21, 23, 25 |
| owner Q-B | 4, 5, 17, 18 |
| owner Q-C | 15, 22, 24 |
| reopened (E02-r2 vs C02/manuscript text) | 11, 12, 32 |
| proposed A | 26, 29, 35 |
| proposed A + C | 28, 34 |
| proposed B | 38 |
| closed | 3 (held by E29 secondary; not_estimable), 20 (human corrector; no participant study; C01 R3 reframed), 27 (designs live in candidate-studies RQ01/RQ02 and §2 here), 30 and 33 (E02-r2 planning ablation with off-target checks; critique half is E29/E47), 31 (C02 line is paper text), 36 (offline section-split design noted, not a product ask), 37 (empty-plan and shuffled controls in E57 entry; MIDI roundtrip E07) |

Counts: owner 21, reopened 3, proposed 6, closed 8 = 38.

Decision: as above. Rationale: §1 evidence. Alternatives considered: closing direct-notes rows as "conceded in the
paper" (rejected: the concession does not answer the question; the ledger asks for an owner ruling on arms).

## 6. Child items (ledger split on main, 2026-12-12)

- **RP-333** (rows 1, 2, 6-10, 13, 14, 16, 19, 21, 23, 26-30, 33-35, 37): needs ask A, then owner Q-A. Closed parts:
  27 (designs), 30/33 (E02 planning ablation), 37 (E57 controls, E07). Proposed status: blocked (ask A; owner Q-A).
- **RP-334** (rows 3, 4, 5, 11, 12, 17, 18, 20, 25, 36): flat vs plan measured once (E02-r2 S3, exploratory);
  extraction measured for the parser only (E42-r2); draft-then-encode and staged arms need owner Q-B; LLM extraction
  needs Q-A. Proposed status: blocked (owner Q-A, Q-B), with the E02 reopen recorded.
- **RP-335** (rows 15, 22, 24): needs ask C, then owner Q-C. Proposed status: blocked (ask C; owner Q-C).
- **Outside the children:** rows 31 (closed), 32 (reopened; its evidence goes to RP-334), 38 (ask B).
