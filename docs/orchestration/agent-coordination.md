# Agent coordination (MG-218)

`include/midigenesis/orchestration/coordinator.h` (mg_core, Qt-free). Role ids `coordinator` and `reviewer`.

## Role contracts

`builtinRoleProfiles()` holds 20 documented contracts. Each has an id, title, stage, responsibilities, inputs,
outputs and limits, and flags for proposing changes and optional provider use.

| Stage | Roles |
|---|---|
| plan | lead_composer |
| analysis | harmonic_analyst, rhythmic_analyst, mix_texture_reviewer |
| proposal | music_theorist, melody_specialist, harmony_specialist, rhythm_specialist, bass_specialist, percussion_specialist, counterpoint_specialist, orchestrator, expression_specialist, transition_specialist, form_specialist, genre_specialist |
| critique | independent_critic |
| revision | revision_specialist |
| review | reviewer |
| coordination | coordinator |

The five MG-218 profiles are backed by existing capabilities:

- `harmonic_analyst`: the MG-204 harmonic review and the MG-206 harmonic-rhythm and voicing review;
- `rhythmic_analyst`: the MG-207 rhythm review and the MG-209 percussion playability review;
- `mix_texture_reviewer`: the MG-211 orchestration review and the MG-208 bass review. These reviews are symbolic
  only: no audio rendering and no mix or loudness claims;
- `reviewer`: the deterministic merge;
- `coordinator`: sequencing, budgets, cancellation and the run log.

The analysts, the reviewer, the critic and the coordinator propose nothing.

## Session

`Coordinator(state, config)` runs the runnable roles (`coordinatorRoles()`) in this stage order:

1. plan
2. analysis
3. proposal
4. critique
5. revision
6. review

Within a stage, roles run in configuration order. The default session is: harmonic_analyst, rhythmic_analyst,
mix_texture_reviewer, music_theorist, transition_specialist, independent_critic, revision_specialist, reviewer.

MG-614: the generation specialists form_specialist, melody_specialist, bass_specialist, rhythm_specialist and
orchestrator are runnable in the proposal stage (after music_theorist, before transition_specialist) but are not in the
default session; a session runs them when it lists them. The AI song flow lists them (`aiSongSessionRoles()`). Each
gets one (track, section) window by track role (`assignSpecialists`), the guard facts of that track (guards, not
quality judgements) in its provider request and the run log, and stages its native candidate for the window as a
proposal. `stagedByRole()` and the report's `staged_by_role` give the staged count per role.

With a brief, `lead_composer` comes first. `run()` stages only the lead plan and returns `awaiting_approval`. The
user approves or rejects it in the state, and the next `run()` continues on the then-current score.

Each role contributes as follows:

- **analysts and critic**: produce findings (role, code, severity, bars, tracks, text);
- **music_theorist**: proposes its `revise_chord` transaction;
- **transition_specialist**: bridges the first boundary that has a track-linked finding, using the best candidate;
- **revision_specialist**: patches the critic's findings.

Other registered roles remain callable directly. Callers can add proposals of proposing roles with `submit()`.

## Merge rules (reviewer)

1. Proposals are ordered by stage, then by submission order. The input order does not matter.
2. An invalid proposal is rejected with its reason. A proposal is invalid when it:
   - was prepared on another snapshot;
   - fails its private dry run;
   - fails the MG-202 lock invariant;
   - has no effect.
3. The footprint comes from the dry run and an MGL diff. It contains:
   - one cell per (track, bar) of every added, removed or modified note;
   - `track:X` for track property changes, which overlaps every cell of that track;
   - `chord@bar` for changed chords;
   - `plan@pointer` for changed plan paths;
   - `*` for plan revisions and reverts, which overlaps everything.
4. A proposal that overlaps an earlier kept footprint is reported as a conflict:
   "conflicts with <id> (<role>) on <cells>; first wins".
5. Every other proposal is kept and staged in the state with its role as author. The coordinator never approves.

## After an approval

The state refuses stale approvals (MG-202). `refresh()` handles each staged session proposal as follows:

- **approved or rejected by the user**: its status is recorded;
- **stale transaction** that does not overlap the changes made since its base: the old pending change is rejected and
  the proposal is staged again on the current score. It still needs user approval;
- **overlapping, plan revision, or base no longer retained**: the proposal is withdrawn with the reason.

## Budgets

| Budget | Default | Range |
|---|---|---|
| role steps (the review step is not counted) | 16 | 1..32 |
| provider calls per role | 1 | 0..4 |
| provider calls per session | 4 | 0..32 |
| output tokens per session | 8192 | 0..65536 |
| proposals per role | 4 | 1..8 |
| proposals per session | 16 | 1..32 |
| findings per session | 256 | 1..1024 |

The coordinator handles exhausted budgets as follows:

- **step budget**: roles beyond it are skipped and logged, and the status is `budget_exhausted`;
- **provider budget**: once it is spent, later roles run offline (logged once);
- **proposal and finding budgets**: entries over the limit are marked `over_budget` or dropped, and logged.

Cancellation (`cancel()`, safe from another thread) is honoured before every role step and while the session awaits the plan decision (MG-221); the staged plan stays decidable.

## Parallel analysis

`parallelWorkers` 2..4 runs the analysis roles concurrently on the same immutable snapshot. These parallel roles run
offline, and their results are joined in configuration order. The outcome equals the sequential offline run. Provider
calls stay sequential.

## Run log

The run log is bounded:

- at most 512 entries; the last one becomes a "log truncated (n dropped)" marker;
- each message is at most 300 bytes;
- path-like or secret-like text is replaced with "[redacted]".

It records role starts, finding counts, proposals, merge decisions, staging, provider calls, budget events,
re-staging and the final status. It holds no prompts, no answers and no credentials, and offline runs are
deterministic (no timestamps). `toJson()` gives the full session report.

## Errors

| Code | Cause |
|---|---|
| `orch.coord.bad_config` | unknown or non-runnable role; duplicate role; out-of-range budget, workers or critic threshold; brief without lead_composer or lead_composer without a brief; revision without the critic |
| `orch.coord.state` | the state refused staging, for example because the pending limit was reached |

## Sources

S069 (tool use: parallel tool use disabled initially). The merge, budgets and run log are internal policy.
