# Research: MG-3947

Read in the code of this branch on 2026-12-22.

## D1: The starting score comes from a compile over the open song

- **Decision**: with locks in the open song, compile the session's plan with that song as base, then ask
  `orch::checkLocksBeforeSaving` with `PlanOnly`. Without locks, compile as today.
- **Rationale**: the compiler already copies locked tracks and notes, keeps locked sections, chords and region locks, and
  refuses what it cannot keep. The check afterwards finds changes in locked bars that the compiler does not look for (MG-3933).
- **Alternatives**: setting lock flags on the compiled score. The locked music would then be the plan's, not the song's, and
  every approval would still be refused.

## D2: When is a lock "in the way"?

- **Decision**: the plan compiles alone but not over the song, or the rule refuses the result.
- **Rationale**: no list of diagnostic codes to keep up to date. A plan with an error of its own fails both ways and keeps the
  message of today.
- **Note**: another tempo, metre or resolution fails with a timeline message that names no lock. The refusal therefore always
  adds what is locked in the song when the compile itself refused.

## D3: Region locks that cannot be read

- **Decision**: no start. Everything may be protected, and nobody can say what.

## D4: Where the roles are told

- **Finding**: today no request of a session role says what is locked. `role_context` lists locks, but only the provider handover
  uses it. The critic's comparison request takes a list of locks, and the session does not fill it.
- **Decision**: a small provider in front of the role's provider adds one paragraph to the system text. The coordinator puts it
  there for each role step, when the score has locks.
- **Rationale**: every role asks through the same provider pointer, single requests and tool turns alike, so no role can be
  forgotten. Without locks the object is not made and no byte changes.
- **Order**: lock text first, then the song's track list (`SongScopedProvider`), then the person's provider chain. The privacy
  step below then finds the track names in the lock text and replaces them (FR-006).
- **Alternatives**: a field in each of the 13 role prompts: thirteen places, new prompt versions, and changed bytes to prove.

## D5: Locks added during the session

- **Finding**: every prepared result is a whole song with the locks the session started with. An open song with one more lock
  refuses all of them, because the result would clear that lock.
- **Decision**: at approval the result takes over the locks of the open song (`withLocksOf`), then the song decides. The rule
  compares the locked music, so only a change that alters it is refused.
- **When**: the version of the open song is the one the session was prepared on, or differs from it only by added locks
  (`onlyLocksAdded`). Everything else is out of date, as today. A cleared lock too: MG-3932 AC-3 asks for it.
  Replaced by MG-4044: any difference in locks alone is accepted (`onlyLocksDiffer`).
- **After an approval** the session's own score still lacks the added lock. The take-over is therefore done for every approval
  and for every stored candidate, not only for the first after the lock.
- **Alternatives**: a lock update inside the session state. It would make all waiting changes stale and stage them again, it
  cannot express region locks, and it stops a session that waits for the plan approval.

## D6: Matching in the take-over

- **Decision**: a track by its number when the result has exactly one track with it, otherwise by its name when the name is
  unique in both songs. Notes by number inside that track. Chords by position, with the same start and symbol. Sections by name
  and first bar. Region locks as stored.
- **Rationale**: the same identities as `orch::lockViolations` (MG-829, MG-3561). A lock without a partner stays missing in the
  result; the rule then refuses and names it.

## D7: Follow-ups, not built

- A session from a brief over a song with a locked track could offer the plan of the open song.
- The AI song page sends its planning request before the session starts. Over a locked song that request is paid for and the
  session then refuses. A check before the planning request belongs to that page.
- After locking and unlocking, the song equals the version the session was prepared on, and the approval is still refused as
  out of date. Built as MG-4044.
- A waiting change that is stored in a song folder stays bound to the version it was prepared on, also after another change is
  approved (behaviour of today). After reopening it is out of date.
