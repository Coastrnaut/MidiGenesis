# Research: MG-1086

## R1 Where the deletion tool lives
- Decision: `mg_ledger spec-lifecycle` next to `spec-history` (MG-1003) in mg_ledger_lib.
- Rationale: reuses the citation file parser, `citeSpecFolder` and the protocol-disabled Git wrapper; one ledger tool
  for the record lifecycle (R8F02 owner: ledger engineer).
- Alternatives: an mg_repo_check subcommand (no process start allowed there; rejected); a CMake script (Git logic
  duplicated, no digest code; rejected).

## R2 How deletion is made exact
- Decision: plan lists files, not folders; apply runs `git rm -q --` once per listed file, then compares `git diff
  --cached --name-status` with the plan (all `D`, same set).
- Rationale: no recursive or wildcard delete (R8F02 "no recursive blind delete"); the staged diff is the proof.
- Alternatives: `git rm -r <folder>` (removes unknown files too; rejected); filesystem remove (bypasses the index).

## R3 How the owner rule is enforced mechanically
- Decision: an authorization record tracked and unmodified at HEAD of the repository being changed, naming the plan's
  SHA-256 and feature ids, the owner amendment, the wave, the approver and the X06 closeout; checked first.
- Rationale: the record is itself part of history (signed wave, reviewable), cannot be forged by an untracked file,
  and binds the approval to one exact plan. This repository has none, so apply cannot change the real tree.
- Alternatives: an environment variable or a `--force` flag (trivially set by accident; rejected); a hard-coded "never
  on this repository" check by remote URL (breaks the future authorized wave; rejected).

## R4 Reader detection
- Decision: `git grep -l -F <folder>` at HEAD over tracked files, excluding `specs/`, the ledger and the given
  citation/plan files.
- Rationale: a reader left behind would break after deletion; literal path search is conservative.
- Alternatives: rely only on the MG-1003 census (covers code sources only; complementary, used by the real wave).

## R5 Real-tree refusal test safety
- Decision: the refusal driver runs apply against `SOURCE_ROOT` only with a plan naming a folder that does not exist
  and an authorization path outside the repository; it records refs, HEAD, `git status --porcelain -- specs .autonomy`
  and the index digest before and after.
- Rationale: proves the refusal on the real tree with no path that could be deleted even under a defect.
