# Research: MG-1456

- Decision: the browser takes an `orch::ArchiveReport` from the host (setArchive). Rationale: buildArchive already
  orders entries (best first, then by MMR); re-sorting would risk disagreeing with the run. Alternatives: rebuilding
  the archive in the panel (needs loop candidates and settings the panel does not own).
- Decision: audition = snapshotAt(revision) then a signal carrying the revision. Rationale: playback belongs to the
  host; a read cannot write. Alternative: a playback call inside the panel (would couple the panel to audio, slot 2).
- Decision: recovered = undecided stored candidates of Interrupted/Uncertain tasks in Active, Paused or Interrupted
  sessions. Rationale: those are what MG-357's restart rule leaves behind; WaitingApproval stays the held drafts.
- Decision: promotion = createBranch(Draft, "recovered/<task key>", candidateRevision, user). Rationale: the candidate
  version already holds the whole change; a branch record is the least write and keeps the session branch as it was.
  Alternative: approveCandidate onto the session branch (would merge without review, against FR-004).
- Decision: register fix tries planRegisters' suggestion for each part of the pair, then octave moves (+12, -12, +24,
  -24) of the second then the first part, clamped to MIDI 0..127; the first plan whose lint lacks the pair's band
  finding wins. Staged with compilePlan (seed 1) on a DocumentBridge attached to a new Draft branch
  "fix/register-<track>" made from the head. Rationale: reuses the compiler and plan bridge; the head is untouched.
  Alternative: storing a plan text draft only (not a pending version; cannot be approved like other proposals).
- Decision: the empty-state action emits generationRequested(tracks, fromBar, toBar); 0/0 = whole song. Rationale:
  starting generation needs provider consent the host owns.
