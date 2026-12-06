# Quickstart: MG-709

```
python -I scripts/experiments/freeze.py --write     # registry + record
python -I scripts/experiments/freeze.py --check
python -I tests/r6/stats/test_multiplicity.py --part registry|unregistered|claim_families
ctest --preset agent-ninja-release -R "^governance\.r6_multiplicity_"
```
