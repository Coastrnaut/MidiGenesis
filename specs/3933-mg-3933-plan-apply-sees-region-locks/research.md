# Research: MG-3933

Read in the code of branch `feat/locks-central` on 2026-12-22; nothing was run for these findings.

## D1. The compiler needs no change

- Decision: only pass the base. `src/mgl/compiler.cpp` already copies `locks.regions` from the base, keeps the ids of notes
  in locked bars that come out equal, and copies locked tracks and notes.
- Consequence: a plan that gives other notes in region-locked bars compiles without an error. The rule before saving finds it.
- Alternative: let the compiler refuse. Rejected: a second rule with its own words, and the command line has the check.

## D2. Where the check runs

- Decision: in the two panels, on the compiled song, with `ControllerSource::PlanOnly` (a compiled plan keeps no controllers).
- Rationale: `wb::loadPlan` is also used by `ws::compilePlan`, the studio commands and the evidence tool. They have their own
  check when they save, with pinned codes and texts. A new error inside `loadPlan` would change these.

## D3. Song folder

- `StudioDocument::commitPlan` compiles again through `ws::compilePlan` with the same seed, guard and base, and the service
  checks with the same rule. The panel's check comes first, so nothing is stored for a refused plan.

## D4. The record of locked material

- Decision: two new keys, `regions` (the summary keys of the region locks, which include the state "unreadable") and `bars`
  (for each locked section and region lock: its range and the protected notes, controllers and chords), written only when there
  is something to write.
- Rationale: `lock_table_sha256` in evidence records is the SHA-256 of this text for songs with locked tracks. Such songs keep
  their bytes.
- What a region lock protects decides what is written: a timing lock writes track, id, start and length of its notes; a content
  lock writes track, id, pitch, velocity, articulation and motif; a full lock all of it.

## D5. The comparison asks the rule, the record stays as a second question

- Decision: `preview` and `approvedComposition` refuse when `checkLocksBeforeSaving` refuses (its text) or when the record
  differs (the old text). The code stays `workbench.lock_changed`.
- Rationale: only the rule names the lock. The record also holds the locked bars of the plan's harmony, which the rule does not
  know.
- One difference is accepted: for a content lock, notes may move into or out of the range, and the record would then differ.
  No proposal moves notes: revise a chord, make a phrase anew, adjust a track. A phrase made anew has new notes, which the
  lock refuses anyway.

## D6. Offered proposals

- `offlineProposals` tries each candidate with `applies`. It gets the same two questions, so FR-008 follows.

## D7. Uses of compositionHasLocks

- `mgl_editor.cpp` (`lockBase`), `workbench.cpp` (`loadPlan`), `fix_preview.cpp`, tests. `fix_preview.cpp` adds region locks
  itself; that copy goes. `loadPlan` with a song that has only region locks now compiles over the base also on the command line,
  where such a plan was refused at saving because the lock was lost. It now goes through if it leaves the bars alone.
