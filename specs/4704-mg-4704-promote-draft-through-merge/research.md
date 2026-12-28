# Research: MG-4704

## R1. Route promote through commitMerge or copy its checks?

- **Decision**: route through `commitMerge` with a promotion option.
- **Rationale**: one merge commit for every door (Studio 2.0 rule: no competing paths); the CLI and MCP promote already
  use `runMergeAction` → `commitMerge` (`src/workspace/merge_action.cpp:298`, `src/cli/studio/studio_branch.cpp:3`).
- **Alternatives**: copy the semantic hold and rememberMerge into `promoteDraft` — two copies drift (the reported fault).

## R2. Decision kind

- **Decision**: keep Promote. MG-2011's rejected-candidate refusal keys on decision Promote (`service.cpp:681-684`), and
  the decisions panel lists promotions by kind.

## R2a. Rejected draft on a partial promotion

- **Decision (lead decision 2026-12-25)**: the change request names the draft head (`promotedFrom`); the service runs the
  MG-2011 refusal on it in the same save. Alternative: a check in `promoteDraft` before the commit; rejected because a
  rejection stored between the check and the save would be missed (the reason MG-2011 reads in the same save).

## R3. Left-out parts

- **Decision**: partial merge (one parent) as `commitMerge` does for `staged.partial()`, and name every left-out part.
- **Alternatives**: refuse when anything is left out — would block every promotion over a lock; rejected.

## R4. Author storage

- **Decision**: labels in the workspace record (`SessionProposalRecord` is in the workspace layer and cannot use
  `orch::ProposalAuthor`), optional for compatibility (FR-007).
- **Open owner decision**: wording for old records ("author not recorded") instead of today's label.

## Code names behind the spec's answers (moved from the spec, 2026-12-28)

- "The same step as Edit > Merge from branch" is `ws::commitMerge`; the promotion that both modes share is `promoteDraft`. `commitMerge` takes an
  optional promotion (the rationale) and then records decision kind Promote. MCP and the command line reach it through `runMergeAction`.
- The author is filled where the session record is built (`src/gui/composer_session.cpp:1090-1110` at 3fc1a5524d); the live announcement took its
  provider and model at `:878-882`.
- The MG-2011 check ran for each merge parent at `src/workspace/service.cpp:681-684`.

## Code facts at 3fc1a5524d (moved from the spec, 2026-12-28)

Part A, Promote draft:

- The studio's Run controls "Promote draft" (`src/gui/studio_shell.cpp:1465-1491`) calls `CollaborativeMode::promote` or
  `AutonomousMode::promote` (`src/orchestration/collaborative_mode.cpp:463`, `src/orchestration/autonomy/autonomous_mode.cpp:284`),
  both `promoteDraft` (`collaborative_mode.cpp:214-270`).
- `promoteDraft` stages the three-way merge (`:224`) but then builds and commits its own request
  (`:239-248`, `song.commit(req, ...)`), outside `ws::commitMerge` (`src/workspace/selective_merge.cpp:2151-2176`). It
  therefore:
  1. never holds on semantic findings (`commitMerge` refuses `ws.merge.semantic` unless they are accepted, `:2154-2163`);
  2. never records what the merge settled (`rememberMerge`, `:2168-2175`), so a later merge does not know it;
  3. records a whole-song merge with the draft as second parent even when parts of the draft were left out (locked notes
     dropped, `StagedMerge::droppedNotes`; the `rest` and `leftOut` lists, `include/midigenesis/workspace/selective_merge.h:98-111`),
     so the draft counts as merged while those parts were neither shown nor refused (`commitMerge` uses a one-parent
     partial merge then, `:2165-2171`);
  4. the studio's success line names only the count taken (`studio_shell.cpp:1488-1491`); `droppedLocked` is counted
     (`collaborative_mode.cpp:252`) but never shown.
- The studio's other merge door (Edit > Merge from branch) already commits through `commitMerge`
  (`src/gui/document.cpp:1217-1229`).

Part B, author on reopen:

- The coordinator writes each proposal's author (`src/orchestration/coordinator.cpp:1270-1281`, `x["author"]`), and the
  live approval announces it (`src/gui/composer_session.cpp:876-884`).
- The saved session record keeps no author: `ws::SessionProposalRecord` (`include/midigenesis/workspace/session_record.h:36-45`)
  and its JSON (`src/workspace/session_record.cpp:54-64, 104-110`) hold id, role, summary, status, base and candidate only;
  the record is built at `composer_session.cpp:1090-1110`.
- After a reopen, `approveRestored` announces the change as made by the session's provider
  (`composer_session.cpp:933-936`: `aiChangeAuthorLabel(offline, rec.providerMode, "", false)`), so an offline-engine
  change in a Claude session is credited to Claude, and a provider change in an offline session to the offline engines.
