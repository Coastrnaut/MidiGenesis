# Research: MG-2777

- R1 Already on main. Decision: name the existing checks; no new scope. Evidence: host_info_macos.cpp (4d8e87de8), nofollow_macos.cpp line 20 (1e32b4ca6), quickstart.cpp lines 146-161 (12bd090b5).
- R2 Running the same check under several names. Decision: one shared `RESOURCE_LOCK`. Rationale: the seam check holds a fixed process lock name and folder; ctest runs tests in parallel (`-j 24` in the gate). Alternative: add modes to the check (rejected: new test code for no new proof).
- R3 Planted faults. Decision: run by hand on the platform that has the behaviour; the macOS and Linux bodies cannot be reverted and observed on Windows.
