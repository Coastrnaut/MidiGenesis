# Research: MG-4889

**Decision**: set the guard on for every plan file opened over MCP.
**Rationale**: `midigenesis mgl compile` without a base song, `midigenesis_ws import` and `workspace.create_song` do; a plan file has no
stored setting that could say otherwise.
**Alternatives**: a switch on `workspace.open_project` (one more way to differ from the person's music); a warning only (still other notes).

**Decision**: name the repairs only when there are any.
**Rationale**: plans without a stuck line keep their answer byte for byte.
**Alternatives**: an empty list always, as `generator.apply` gives.

**Decision**: no golden song or pinned hash is expected to change.
**Rationale**: the plans in the MCP tests were compiled with a published program (build c3c9a59fe9) with and without the guard: the MIDI bytes
are equal for all but the one plan that is stuck on purpose. The revision id leaves the guard setting out (MG-1544). Fragments of joined
strings could not be compiled alone; the plans of `engine_that_played_check` were put together by hand and are equal too. The shared build
confirms it.

**Known effect**: `generator.apply` on an opened plan file now keeps the guard, so its answer has `pad_bass_repairs`, empty when nothing was
repaired; its schema has the field since MG-1544.
