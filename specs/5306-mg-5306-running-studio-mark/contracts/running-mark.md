# Contract: the running mark (internal, between studio processes of one user)

Unchanged in form from MG-5277; this feature only fixes who holds it and how the folder is read.

1. A studio marks itself in `<folder>` before its first reservation there: it takes the named lock of a fresh token on its
   holding thread, then writes `running/<start ms>-<token>.run`. If either step fails, it is unmarked and tries again at its next
   send.
2. While the process runs, the lock stays held, whatever thread made the send (FR-001).
3. A reader counts as running every run file whose lock it can't take; a run file whose lock it can take belongs to a studio
   that has ended. A name that isn't a run file's name is passed over (FR-002). A lock the system can't create, or a folder that
   can't be read, means "can't tell": nothing is given back.
4. Run files of ended studios are removed by an opening only beside a written give-back, and by any studio that marks itself
   (FR-004, FR-005).
5. No process numbers are used.
