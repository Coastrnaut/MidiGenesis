# Research: Comp parts from several draft takes

- Decision: takes are branch heads of the same workspace. Rationale: drafts and alternatives already hold each attempt;
  stable track ids match across them. Alternative: imported MIDI takes (out of scope; MG-1392 imports a file as a version,
  which can then be a take).
- Decision: audition is recorded as the content key the transport loaded (candidate audition owner). Rationale: the MG-512
  transport is the single playback owner and keys name exact material; an edit changes the key, so an older audition no
  longer counts.
- Decision: accept stores a manual_edit by the person with the start head token. Rationale: the person's composition;
  stale and lock checks stay the service's.
