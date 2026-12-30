# Research: MG-5334

- Decision: use the existing code `pianoroll.track_locked`. Rationale: the next step, the command line and the draw tool already know it.
  Alternative: read the word "track_locked" in the message; a changed word would break it silently.
- Decision: ask for the lock before the scope in direct edits. Rationale: a locked track is never in the scope, so the later check could only be
  reached when the lock came after the scope was made. The order changes the reason, never the result: both refuse.
- Decision: with several notes under the pointer, a chosen locked track comes before a track that wasn't chosen. Rationale: the person chose it.
