# Research: MG-4783

- **Decision**: count all loops of the run, not `openRunLoops`. **Rationale**: that list leaves out finished loops (answered roles) and replaced
  generations, so a run killed in its third role would show too few requests. **Alternatives**: the budget record: it is per song, not per run, and an
  offline test or a free model has none.
- **Decision**: a tool-loop record that can't be read is an error of the count. **Rationale**: `openLoops` skips an unreadable start record; for a statement
  about money a skipped record would be a silent zero. `openLoops` itself is unchanged, so the resume behaves as before.
- **Decision**: the resume record gets the optional field `requests`: `recorded` (a model that costs money: every request is recorded, MG-4749), `free` (the
  model does not charge: requests without tools are not recorded), absent (older records, or a run resumed with the other kind of model: not known).
  **Alternatives**: inferring it from `base_song`: that field is also in records of a free model, whose requests are not all recorded.
- **Decision**: a paid run started from the brief also keeps the record, without a plan. **Rationale**: otherwise its crash leaves nothing that names the run,
  and FR-005 can't be met. `resumeInfo` has a reason of its own for it: a run from the brief has no Resume.
- **Decision**: a run of a free model, started in the Session tab, keeps the record too, without a session and a plan. **Rationale**: without it the restored line
  can only guess, and said "nothing was sent" (research recheck, finding 6). **Alternatives**: a saved session for it as for a paid run: that would add tasks to the
  song for a run that is never resumed.
- **Decision**: one rule for a resume without its model: MG-4765's `modelRefusal` and the check after the consent question, with the text of ruling 344.
  **Rationale**: two checks would drift apart. This feature therefore contains MG-4765 and joins with it or after it.
- **Decision**: "(charged)" only when every model of the run was reached through the Claude API. **Rationale**: what another server's operator charges is not known.
- **Decision**: the sentence shows again at each opening until another run starts or the run is finished. **Rationale**: it stays true, and hiding it would
  need a write on opening (FR-007).
- **Decision**: "unanswered" is every request that left, or may have left, without a stored answer, provider refusals included. **Rationale**: whether a
  refused or lost request is billed is decided by the provider; "may" is the honest word.
