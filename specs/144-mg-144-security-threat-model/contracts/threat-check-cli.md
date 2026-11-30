# Contract: scripts/threat_check.py
`python -I scripts/threat_check.py [--root DIR] [--write]` → exit 0 clean (regenerates the model with --write); 1 with `THREAT <id> <problem>` / `SURFACE <file>:<line> <call>` / `STALE` lines; 2 IO error.
