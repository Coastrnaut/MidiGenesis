# Research: MG-1073

## R1 Releasing notes on switch and stop
- **Decision**: reuse MidiOutputService::stop() (safe reset: note-off for each sounding note, then all-notes-off) for the
  external output and the transport stop for the in-app synth; MG-1072's plan supplies the release list and channels
  for the state text and the tests.
- **Rationale**: the safe reset is already proven (MG-500); a second note-off path would duplicate it.
- **Alternatives**: sending planned note-offs by hand (duplicates the safe reset; risk of missing device-held notes).

## R2 Provider state source
- **Decision**: host-set state on the panel.
- **Rationale**: keeps the panel free of consent/provider logic (MG-1078 owns authorization); tests set it directly.
- **Alternatives**: panel queries the consent service (couples GUI to the provider stack, harder to prove zero calls).

## R3 Duplicates outside a job (decisions panel, dock)
- **Decision**: equal whole-song key among candidates of the same task and base revision.
- **Rationale**: same base → material outside the scope is equal, so the whole-song key equals the scoped comparison;
  no job service is needed in those panels.

## R4 Difference wording
- **Decision**: "+A -R ~M notes, bars F-T" plus an accessible description spelling out added/removed/changed.
- **Rationale**: compact in a table cell; the long form is read by screen readers; facts only.
