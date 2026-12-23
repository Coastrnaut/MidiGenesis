# Research: Usage state per login

## R1 One file per login, not one file with a map of logins
- Decision: one file per login, named by the first 16 hex digits of the existing login key.
- Rationale: a write of one login can never touch another login's bytes; the content format and the parser stay as
  they are; the file name shows only a hash (AC-5).
- Alternatives: one file holding a record per login (every write rewrites all logins, a damaged file stops all logins).

## R2 Takeover of the previous file
- Decision: when the login has no own file and the v3 file names that login, copy its bytes into the login's file
  under the write lock (re-checking that no own file appeared meanwhile), log one line, never change the v3 file.
- Rationale: nothing the previous file holds is lost (stop, counts, open start record, extra usage); a previous program
  running beside this one keeps its file (MG-4108 rule).
- Alternatives: rename the v3 file (an older program would lose its state); parse and rewrite (drops fields outside
  their hold, harmless but not needed).

## R3 Unreadable state
- Decision: a file that exists but cannot be opened, parsed, has another schema or names no or another login (own file)
  after 2 s of retries stops reads with `cli.usage.state_unreadable`; a previous file naming another login is ignored.
  Writes check the own file first and leave an unreadable one as it is.
- Rationale: AC-3; replacing is atomic, so a reader only sees a whole file; retries cover a file being replaced.
- Alternatives: treat as "no state" (the fault class this item closes).

## R4 Turn and locks
- Decision: the machine-wide turn lock and the write lock stay shared by all logins.
- Rationale: MG-3773 (reads take turns); the write lock is held for milliseconds; 60 lanes of one login still see one
  open start record in their own file, so they make one read (AC-4).
