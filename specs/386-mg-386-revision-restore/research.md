# Research: MG-386 Revision restore

Sources: S734 (new; git-revert), S322 (existing; Logic Pro project alternatives and backups). Notes:
docs/round3/research/mg-386-revision-restore.md.

| Decision | Rationale | Alternatives |
|---|---|---|
| Restore appends a new version | Reverting records new commits and keeps the original history intact; resetting moves the branch and can lose work (S734) | Move the head back (rejected: history rewrite) |
| Whole-envelope restore with exact hash | Acceptance: exact restored content hash | Partial restore (covered by MG-384 selective merge) |
| Restore decision in the same transaction | MG-338 decision trail; traceable without transcripts | Event only (rejected: decisions table is the audit of person choices) |
| Preview with the MG-383 summary first | Person sees what changes before writing | Restore without preview (rejected: surprise) |
| Lock state follows the target (as undo) | Existing service rule for restore kinds; locked-in-both material cannot differ | Refuse any lock change (rejected: would block undo-like restores) |
