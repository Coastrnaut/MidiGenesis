# Research: MG-752

- Decision: client inside studio.py reusing run_child/templates. Rationale: same transcript and diagnostic codes (FR-002) with no second code path. Alternative: separate module importing studio.py (more files).
- Decision: generated block compared to a fresh generation from the live catalog. Rationale: acceptance "equals a fresh generation"; no committed catalog snapshot exists. Alternative: dynamic wrappers at import (no check possible of "every command has a wrapper" as text).
- Decision: lint via Python `ast` on run.py and same-folder imports. Rationale: stdlib, deterministic, reports file/line. Alternative: regex scan (misses aliases).
- Decision: tests as cmake -P drivers. Rationale: C++-first/CMake rule and the existing operator tests pattern; no new Python test file.
- Decision: replay through MG-740 `op replay`. Rationale: R6-185 identity semantics live there; implement waits for MG-740 on main.
