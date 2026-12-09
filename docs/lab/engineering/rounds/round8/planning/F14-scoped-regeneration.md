# R8F14 planning note: scoped regeneration, locks and transactional safety

Status: static planning, no MG ids yet. Group G3 (predecessor of F15/F16/F17, F18 regional guide and the F19 stored-id
rule), slot-5, branch round8/plan-g3-f19. Temporary note: folds into the feature specs when ids exist, then deleted.
Source: round8-master-plan.md §1.3 (edit.cpp, StudioDocument::apply, variant_jobs paragraph), §3.2 reuse matrix row
"edit.cpp, StudioDocument::apply, workspace/region_locks", §6 R8F14, §6.2 F14 ACs (and R8F21-AC04/05 shared). Code read
at e2e2415c6.

## 1. Scope

Handle: "Start existing regenerateRegion, StudioDocument::apply and variant caller. Confirm same-pitch collision between
fresh and retained locked/crossing notes, end clipping and exact policy; independently test existing copy-on-success
caller transaction and direct function contract (not proven UI atomicity defect). Correct verified overlap issue under
separately approved behavior spec ... Define half-open scope and crossing-note/overlap policy, accepted revision and
candidate proposal ... Avoid changing protected notes to make overlap disappear; refuse/choose eligible alternative."

| AC | Short form |
|---|---|
| R8F14-AC01 | Lead bars 5-8 selected, melody/chord locks: changes only in scope, locks exact; planted one-tick outside change rejected |
| R8F14-AC02 | Crossing note: protected span retained or explicit refusal, no silent truncation; independent overlap pairing |
| R8F14-AC03 | Stale revision: proposal at A, user edits to B, accept A refused with regenerate path, B intact |
| R8F14-AC04 (= R8F21-AC05) | Audition/reject leaves accepted revision unchanged; accept then undo restores exact events; cancel/crash creates no partial accepted edit |
| R8F14-AC05 | Determinism: same seed/scope/base/version -> same proposal; unrelated locked role unaffected |
| R8F14-AC06 | Imported owned hook locked; bass/drums generated in scope align; private input not exported |
| R8F21-AC04 | Repair inside protected scope refused or scope change asked; original exact |

Folded in from the G3 F19 note: the stored-strategy silent swap (§2, §3.4).

## 2. Current-code facts (file:line)

Direct function (`src/generators/edit.cpp`, `include/midigenesis/generators/edit.h`):
- `edit.h:30-39` `RegenSpec {tracks, startBar, endBar (exclusive), seed, strategy}`, `RegenReport {notesRemoved,
  notesAdded, log}`. Comment at `:37-38` promises "every event with an onset outside the region, every other track and
  every locked note stays byte-identical".
- `edit.cpp:127` `regenerateRegion(Composition& c, const RegenSpec&)`. Checks `:128-135`: bad region, no tracks, unknown
  track, **whole-track** lock (`regen.locked`).
- `edit.cpp:144` **silent strategy swap**: `spec.strategy` if given, else `t.engine` if the registry contains it, else
  `drums_rock` / `bass_root_fifth` / `contour_arch` by role. `:145` `regen.unknown_strategy` only for an explicit bad id.
  The log line at `:173` names the strategy used ("... with bass_root_fifth") but does not say the stored engine was
  missing or replaced.
- `edit.cpp:146-155` range from the track's existing notes +-2 (or instrument); drums 27..87.
- `edit.cpp:156` `reg.run` on substream `"regen:" + trackId`.
- `edit.cpp:159-163` kept notes: every locked note and every note whose **onset** is outside [a, b). A note that starts
  before `a` and sounds into the region is kept at full length (crossing note).
- `edit.cpp:164-170` fresh notes inside [a, b) get new ids; `:166` duration clipped to `b - start` (end clipping).
  **No same-pitch overlap check** between fresh notes and retained locked or crossing notes: the collision risk in §1.3.
- `edit.cpp:141-174` tracks are mutated **in place, one after another**: if track 2 fails (`:145` or `:157`), track 1
  is already changed in `c`. The function is not atomic; callers decide.
- Region locks (`include/midigenesis/core/region_locks.h:31-73`: `RegionLock`, `regionLockViolations`,
  `noteSoundsIn`) are **not consulted** by `regenerateRegion`; only note `locked` and track `locked` are. Region and
  section locks are enforced later at commit.

Callers:
- `src/gui/mainwindow.cpp:1668-1684` `regenerateSelection`: selection end **rounded up to a whole bar**
  (`eb.tickInBar > 0 ? +1`), then `doc_->apply(...)`. The `RegenReport` (including the log) is discarded, so a swap or
  count is never shown.
- `src/gui/document.cpp:342-353` `StudioDocument::apply`: runs the op on a **copy** (`Composition next = comp()`) and
  commits only on success (`commitEdit`, `:132-155`), so the UI path is copy-on-success. `commitEdit` can return
  "pending" (debounced store, `:136-141`); a later flush refusal (`ws.service.stale`) refreshes the bridge (`:154`).
- `src/orchestration/variant_jobs.cpp:332-347` `nativeVariantGenerator`: copies `w.base.envelope.score`, builds the
  spec from the scope (`fromBar - 1`, `toBar`), runs regen on the copy, returns a `NotePatch` (`patchBetween`). Proposal,
  not accepted state.
- No CLI or MCP caller of `regenerateRegion` was found (`grep` over src/); MCP `edit.apply/preview/compare/undo` go
  through other edit paths (`src/mcp/edit_tools.cpp`), to audit.

Workspace transaction (`include/midigenesis/workspace/service.h:1-11, 225-245`): single compare-and-commit path; stale
base token -> `ws.service.stale`, nothing stored; `orch::lockViolations` (`include/midigenesis/orchestration/state.h:268`)
before every mutation -> `ws.service.locked`; one store transaction per commit; `commitSequence` for ordered undo
steps. `include/midigenesis/workspace/scope_check.h:28-47` `DeclaredScope`, `validateDeclaredScope`,
`outOfScopeNoteIds`, `lockedSectionNoteChanges`. `include/midigenesis/workspace/candidate_promotion.h:32-50`
candidate verify/stage/commit with stale refusal.

Existing tests: `tests/unit/test_edit.cpp:94-126` (Qt test: report counts, locked track refused, bad region,
determinism). No independent core-standalone fixture for crossing notes, same-pitch collision or multi-track failure.

## 3. Proposed design

### 3.1 Scope and policies (written into the spec, then tested)

- Scope = half-open tick span [a, b) per selected track, from bars or from exact ticks. The UI's round-up to whole bars
  stays, but the widened scope is shown before generation ("bars 5-8 (selection widened to whole bars)").
- Eligible notes to replace: unlocked, onset in [a, b), not covered by a region lock (`noteSoundsIn` with notes kind).
- Crossing-in notes (onset < a, end > a) and locked notes are **protected**: never shortened, moved or removed.
- Fresh notes: onset in [a, b); duration clipped to b (current behavior, kept). New rule: a fresh note that would
  overlap a protected note of the **same pitch** on the same track is shortened to end at the protected onset if that
  leaves >= 1 tick and starts before it; otherwise it is dropped. Each drop/shorten counts in the report
  (`overlapShortened`, `overlapDropped`). Protected notes are never changed (plan: "avoid changing protected notes to make
  overlap disappear"). If every fresh note is dropped the result is `regen.no_eligible_notes`, not an empty success.
- Crossing-out notes (onset in [a, b), end > b) that are eligible are replaced like today; the policy names it.

### 3.2 Atomic direct contract

`regenerateRegion` becomes all-or-nothing at the function level: it works on an internal copy of the selected tracks
and writes them back only when every track succeeded. Callers already copy, so their behavior is unchanged; the change
removes the "track 1 changed, track 2 failed" state for any future direct caller. Proven by a failure-injection test
(second track with an explicit unknown strategy) that compares `c` before and after byte for byte.

### 3.3 Locks inside the function

Read `regionLocksOf(c)` once; notes covered by a region lock (notes kind) are protected like locked notes. A selected
track fully covered for the whole scope returns `regen.region_locked` (refuse, do not silently produce nothing). Commit
still re-checks with `lockViolations` (defense in depth).

### 3.4 Stored strategy: no silent swap (with F19)

Replace the `edit.cpp:144` expression with F19's `resolveStoredStrategy({t.engine})`:
- caller gave `spec.strategy` -> use it (unknown -> `regen.unknown_strategy`, unchanged);
- stored engine registered and Active/Deprecated -> use it (Deprecated adds a report warning naming the replacement);
- stored engine **Retired** -> refuse `regen.retired_strategy`, naming the replacement and the explicit migration;
- stored engine empty or unknown -> keep the role default (so existing projects and imported MIDI still work) but
  **report it**: `RegenReport::substitutions` gets {track, stored, used, reason} and the log says "stored engine 'x' is
  not available; used role default 'bass_root_fifth'". The UI (`mainwindow.cpp:1681`) and the variant job surface the
  report instead of discarding it.
Until F19's interface exists, F14 implements the same three outcomes with `reg.contains` and treats "Retired" as absent.

### 3.5 Report and proposal

`RegenReport` gains `scopeStart`, `scopeEnd` (ticks), `protectedKept`, `overlapShortened`, `overlapDropped`,
`substitutions`, and the `strategy` per track. Old fields and log lines stay. Variant proposals carry the report next
to the `NotePatch`.

### 3.6 Accept, reject, undo, stale (AC03/AC04)

No new mechanism: proposals stay candidates; accept = `commitPromotion` / compare-and-commit with the base token;
stale -> `ws.service.stale` plus a "regenerate on the current version" action; undo = the workspace's own revision
restore. F14 adds tests, not code, for these, plus one check that audition/preview (`beginPreview`) never commits.
Crash/cancel during preview or save: reuse existing durability fault injection (`workspace/disk_fault.h`).

## 4. File ownership

Owns: `src/generators/edit.cpp`, `include/midigenesis/generators/edit.h`, `tests/core_standalone/regen_scope_check.cpp`
(new, Qt-free independent fixtures), F14 fixtures. Touches with coordination: `src/gui/mainwindow.cpp` (`regenerateSelection`
only; F23 owns other UI), `src/orchestration/variant_jobs.cpp` (`nativeVariantGenerator` only; F20 owns the rest),
`tests/unit/test_edit.cpp` (keep, F24 decides where it lives). Reads only: region_locks, scope_check, workspace
service, F19 `recipes.h`. Does not touch song.cpp (F17/F18) or analysis (F13).

## 5. Predecessors

F06 baseline (record current regen outputs for parity), F07/F08/F09 seams for edit.cpp, F11 independent SMF/event reader
(overlap pairing for AC02), F13 finding type (repair refusal reported as a Finding, R8F21-AC04), F19 initial interface
(`resolveStoredStrategy`). F14 is a predecessor of F15 (context-aware regen uses the same safety for B and C arms).

## 6. Independent oracle and tests

Reviewer-written hand fixtures at 480 PPQ, compared by an independent event diff (not `patchBetween`, not the product's
scope checker):
- AC01: 4 tracks x 16 bars; lead bars 5-8 selected; locked melody notes and a chord-locked region. Expect: only unlocked
  lead notes with onset in [7680, 15360) differ; every other event equal. Planted negative: a product mutation that moves
  one note at tick 15360 (first tick after scope) must be caught by the oracle and by commit.
- AC02 crossing: a C4 starting at bar 4 beat 4 lasting into bar 5; fresh C4 at bar 5 beat 1 -> shortened/dropped as the
  table says; the crossing note unchanged. Same with a locked in-region note. Report counts match.
- Atomicity: two selected tracks, second fails -> composition byte-identical to before.
- Silent swap: track with `engine = "no_such_engine"` -> role default used and `substitutions` names it; with a
  test-only Retired status -> `regen.retired_strategy`, composition unchanged.
- AC03: workspace fixture: proposal at A, person edits to B, accept A -> `ws.service.stale`, B hashes unchanged.
- AC04: two proposals on A, audition and reject both -> A canonical hash unchanged; accept one, undo -> exact A events.
- AC05: same seed/scope/base twice -> identical patch hash; different seed -> no quality claim.
- AC06: owned synthetic hook (hand-written SMF) imported, locked, bass/drums generated in scope -> hook events identical.
- Parity: for regions with no protected same-pitch collision, new output equals F06-recorded old output byte for byte.

## 7. Risks

- Behavior change in generated notes (overlap rule) touches historic determinism; needs the separately approved
  behavior spec the plan asks for, and parity proof where no collision exists.
- Surfacing reports in the UI overlaps F23's work; keep it to one status line until F23.
- Region-lock reading inside the function could refuse edits the commit path used to accept with a different message;
  test both paths give consistent codes.

## 8. Open questions (recommended default in bold)

- Q1 Same-pitch collision with a protected note: **shorten the fresh note, else drop it; never touch protected notes**;
  alternative: refuse the whole regen (too strict for dense parts).
- Q2 Unknown stored engine: **keep role default, report it** (announced, like MG-636); Retired: **refuse**.
- Q3 Atomic direct function: **yes, internal copy and write-back**; cost is one track copy per call.
- Q4 Whole-bar widening in the UI: **keep, but show the widened scope** before generation.
- Q5 Region locks in the function: **honor them (protected), refuse fully covered tracks**; commit check stays.
