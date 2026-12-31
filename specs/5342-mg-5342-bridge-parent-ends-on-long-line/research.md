# Research: MG-5342

- Decision: keep the connection for up to one second after the refusal. Rationale: on Windows, closing a named pipe on the serving side throws
  away what the other side hasn't read yet; the bridge waits for its answer at that moment and reads it at once. Alternative: close directly;
  then the refusal is often lost and the bridge only sees a lost connection.
- Decision: read and drop during that second. Rationale: a bridge that is still writing the rest of a long line isn't blocked, and on Linux and
  macOS closing with unread data would throw away the answer.
- Decision: no new failure in the host's record. Rationale: a lost bridge isn't recorded there today either; MG-1212 judges the run.
