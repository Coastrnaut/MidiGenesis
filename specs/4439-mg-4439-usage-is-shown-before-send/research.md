# Research: The usage is shown before a send (MG-4439)

- **When to read.** Decision: when the window is shown for the first time and the song has a consent. Rationale: reading starts Claude Code, and the
  consent comes before that. Alternatives: when the text is prepared (starts a program for a window that may never open); always at opening (a start
  before the consent).
- **A press that had to read.** Decision: it shows the usage and does not send. Rationale: the promise is "before every send you see". Alternative: a
  short pause before the send; a person can miss it.
- **Reading beside the window.** Decision: a thread, as for the send. A reading can take 300 seconds and wait 390 seconds for its turn; until now
  that stood still in the window. Alternative: keep the wait in the window; then it can't be closed.
- **Stopping.** Decision: the reader takes a stop flag and looks at it where it already looks for Offline, about every 250 ms. Rationale: the
  program is ended by the code that ends it for Offline. Alternative: `cancel()` of the route; it belongs to the send, which another window can have
  running.
- **A stopped reading is no failure.** Decision: it closes its start record and is not counted, as for Offline (MG-4227). Rationale: a counted failure
  holds the login for 60 seconds, and eight stop it for 30 minutes. The log line says `possible_send`, as for Offline.
- **Two readings in one studio.** A song batch uses the same route object as the window. Decision: the second one waits for the first inside the
  route. Rationale: the turn lock lets only one program run, but the values that a reading keeps in the object were not protected.
- **Closing.** Decision: the window stops the reading and waits for its end. Rationale: nothing may use the route after the window or the studio is
  gone.
