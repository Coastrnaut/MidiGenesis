# Research: MG-5362 (code read at b8f8474f4c; nothing was run)

## What is there

- `runParallelBatch` stores a part as a candidate when it is held back or when `storeJobCandidates` is on (`src/orchestration/parallel_roles.cpp:533`).
- Three callers turn it off: `concurrent_realisation.cpp:217` and `:243`, `full_song_workflow.cpp:912` ("the merged draft is the stage's durable result").
- After the loop (`:569` to `:584`) four ways lose the parts when it is off: the head can't be read, the head moved (`baseMoved`), `candidateEnvelope` fails, `saveCandidate` fails.
- In the loop, `if (!stored.ok()) return` (`:536`) also loses the fitting parts before it and every part after it.
- With the option on, the parts before the failure are stored, but the ones after a failed candidate are lost too.
- `runFullSongWorkflow` never reads `baseMoved`. Its windows keep `Merged`, `recordMissingParts` counts them as written, and `songOutcome` says `Complete`. That is a false
  statement to the person, not only a loss. Its later batches start from the old version, so each of them moves as well.
- `edit_transaction_scope.cpp` states for a moved base "no merged draft, candidates kept". With the option off that statement is false today; this feature makes it true.
- `runConcurrentRealisation` uses a store of its own in memory, made and dropped in the function. Nobody can move its draft, and nothing of it is durable.

## Decisions

**D1. Keep only when the draft isn't stored.** Rationale: a five-minute song has dozens of windows; the caller turned single candidates off for that reason.
Alternatives: always store (fills the list, changes every compose's stored state); drop the option (the same).

**D2. The error stays the first one.** Rationale: callers decide on its code (exit codes, the pause after a failed save). Alternative: a new code "kept"; it would hide a full disk.

**D3. The batch still says `merged` for a moved draft.** Rationale: `parallel_roles_check.cpp:292` asks for it, and the digest holds the outcome. The compose translates it for
the person. Alternative: a new outcome; it changes the digest and every switch over the outcomes.

**D4. The compose stops after a moved draft.** Rationale: later windows build on the harmony that is only a candidate now; with an AI service each more would cost money.
Alternatives: go on from the newer draft (later parts fit nothing), go on from the old one (today; every later batch is lost to the song too).

**D5. No join into the newer draft.** Rationale: a joined draft of an old base over newer work is what the head check prevents. The person decides with the candidate list.

## Overlaps

- **MG-5162** (pending, no folder): "every merged paid answer is still in the song" after a move. User Story 2 here covers it. Two ids for one repair; the lead decides.
- **MG-4723**: its FR-001 (a `merged_draft` part is stored) is in the code since 19fc5605cd; its edge case leaves the moved draft to MG-5162. Both touch the same loop; whichever
  joins second merges by hand.
- **MG-1237** (its T013) made the held-back part independent of the option; kept.

## Not found out

- Whether the studio can change a draft while an assistant composes into it was not traced. The store lock of the command line makes it impossible there.
