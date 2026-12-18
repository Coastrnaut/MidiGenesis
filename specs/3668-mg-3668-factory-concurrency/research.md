# Research: MG-3668

- Decision: Windows job object with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE, assigned right after the start; children
  started later join it. Rationale: the harness's children.py used the same mechanism. Alternative: taskkill /T (a new
  program start, rejected). Limitation: a grandchild started in the few milliseconds before the assignment would escape;
  the CLI starts its children much later.
- Decision: POSIX process group (setpgid in the child, kill(-pgid)). Rationale: standard group signalling.
- Decision: a usage source function asked under the runner's lock before each start. Rationale: MG-3662 can plug in an
  automatic reader without changing the guard.
- Decision: a model refusal holds only its cell (parity row 75); spend stops; 429 pauses (CLAUDE.md, no key switch).
