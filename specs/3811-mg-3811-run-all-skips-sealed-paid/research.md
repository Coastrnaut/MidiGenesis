# Research: MG-3811

- **Decision**: skip in the plan, not at the start of an entry. **Rationale**: the plan runs before reuse is looked up,
  so a skipped entry or its dependent can neither start nor reuse an older record. **Alternatives**: filter the ids out
  of the set (then nothing would record them, against AC-1).
- **Decision**: skip rows win over an entry-text mismatch and over a failed self-check. **Rationale**: the reason a
  reader needs is that the entry is sealed.
- **Decision**: the skip set is part of the plan stage's inputs when it is not empty. **Rationale**: a run resumed after
  an entry became sealed must plan again. **Alternatives**: always add it (would change every journal).
- **Decision**: refuse a resume whose folder holds a record of an entry that is skipped now. **Rationale**: the bundle
  packs every file of the folder, so the old record would travel in it; deleting it would destroy someone's result.
- **Decision**: `complete` stays the outcome word. See the spec's Clarifications.
- **Decision**: the reproduction leaves out table lines that name a skipped entry, and counts them. **Rationale**: the
  other two choices are to fill in the older record (against AC-3) or to report a difference that says nothing.
- **Finding**: on the repository today the sealed entries are E43 and E63; E39 and E26 depend on them, so a full run
  records four entries as not run and starts 38. No registered entry is paid. E39 has a committed result, so a
  reproduction lists E39 as skipped, and claim lines that rest on E39 without naming it may differ.
- **Finding**: E26 starts a full run of its own. It is a dependent itself, so a full run never reaches it.
- **Finding**: the clean-room run hands the current sealed list to the full run it starts, so it skips the same entries.
