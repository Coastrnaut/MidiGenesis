# Data model: proposal review guard (MG-1581)

- **ClashSplit**: usable (NotePatch), clashing (NotePatch), clashBars (1-based, ascending), reasons (text per clashing
  part), sourceHash (notePatchHash of the proposal), message.
- **PartialAccept**: commit, split, appliedHash.
- **proposal.partial** event (schema mg.proposal.partial/1): source, applied, pending (patch JSON), clashBars, actor.
- **CellConflict**: first, second (proposal ids), reasons.
- **RoleEditChoice**: commit, chosen, declined, declinedHash.
- **proposal.declined** event (schema mg.proposal.declined/1): chosen, declined, declinedHash, reasons, actor.
