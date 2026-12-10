# Research: MG-1103

R1. Derangement. Decision: Fisher-Yates via `mg.kit.order/1` with the recorded seed, retried with index+1 until no
fixed point (at most 64 tries, else `derangement_failed`); the tries count is recorded. Rationale: recomputable by
research. Alternative: cyclic shift by one (rejected: no seed variation).

R2. N3 note choice. Decision: locked notes sorted by (onset, track, pitch); first k with pitch < 127; output is a
copy with only those pitches +1. Rationale: deterministic, named in the manifest.

R3. Expectation proof. Decision: manifest stores expectation sha256 and git commit at first run; compare refuses on
change. Rationale: SC-004.

R4. Oracle separation. Decision: the oracle runs as its own process on the control folder and writes its own JSON;
compare only reads files. Rationale: FR-007.

R5. P1 gating. Decision: compile-time absence of the MG-1059 operation in the registry → `not_run needs_MG-1059`.
