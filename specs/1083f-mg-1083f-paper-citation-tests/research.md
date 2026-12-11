# Research: MG-1083f

## R1 test_citations.py
- Decision: stays Python whole. Its groups recount, cache and keys load citations.py through importlib and patch socket
  functions in-process; pins runs evidence.py release pins (pending MG-1084) as a subprocess.
- Rationale: citations.py is the approved citations exception; rule T4 keeps tests that import retained Python
  in-process and names citations.py's test.
- Alternatives: port the recount/cache/keys groups to C++ against the native sources check (MG-1017): rejected, that
  would test a different subject and leave citations.py untested while it remains the exception.

## R2 residual_family_holm_once.py
- Decision: stays; retires with oracle_evidence.py (slice MG-1083c helper) and evidence.py (MG-1084).
- Rationale: it counts calls of stats.holm inside a Python module by monkeypatching; no native process can observe it.
  The native side of governance.r6_family_holm_once (family_holm_once.cpp) already holds the converted assertions.

## R3 tmpclean.py
- Decision: stays while any of its 20 importers stays; it has no assertion of its own.
