# Contract: a provider for these panels

For whoever connects one later, and only after MG-4956 is on main:

- The sender of a revision request runs on a background thread and can outlive the panel, the song and the window. It must own everything it
  uses and must end by itself (its own time limit).
- It returns the answer or an error. It doesn't store the outcome.
- The panel must be given the way to open the song's store; the studio already hands it over.
- The kind "revision" and the request's number go to the list of paid calls (MG-4789).
- A generator for variants that belongs to a provider is waited for when the panel closes.
