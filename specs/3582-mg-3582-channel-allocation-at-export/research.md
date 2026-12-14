# Research: MG-3582

**Compatibility rule.** Decision: identical program and controller list, no overlapping same-key notes. Rationale: in GM one channel has one program, one controller state and one note per key; anything less leaks between lanes. Alternative: allow controllers that only one lane has; rejected, its value would apply to the other lane's notes.

**Keep document channels first.** Decision: yes. Rationale: MGL already allocates 15 melodic channels and drums on 10 (src/mgl/arrangement.cpp:72-90); such songs must export unchanged. CHANNELS REPEAT (src/mgl/coverage.cpp:48) shares channels without a check; the plan keeps those shares only when compatible.

**Ports vs files.** Decision: the plan speaks of ports; one song per port, which the caller writes as one file per port or sends to one output per port. Alternative: one file with port meta events; rejected, many players ignore them.

**Where the source route lives.** Decision: on the track, optional, saved only when set. Alternative: song metadata keyed by ID; rejected, it drifts when tracks are removed. Codex: "Keep the original route for exact replay."

**Wiring.** CLI, studio and MCP export entry points are shared catalogues (BUILD-1000 rule 10); handed to the lead.
