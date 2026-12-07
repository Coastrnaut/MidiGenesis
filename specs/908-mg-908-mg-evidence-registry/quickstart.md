# Quickstart: MG-908

```text
ctest --preset agent-ninja-release -R "^(evidence\.r7_registry|evidence\.r7_selfcheck|evidence\.r7_transcript)$"
```

Expected: 3 of 3 pass, with pass lines `r7_registry: OK`, `r7_selfcheck: OK` and `r7_transcript: OK`.

Manual:

```text
mg_evidence registry check --json            # equals: python -I scripts/experiments/evidence.py check
mg_evidence registry order                   # 42 entries in Kahn order
mg_evidence transcript verify --session S --sessions out/r6-operator
mg_evidence canon x --form sk-ant-abc        # exit 5, evidence.validation.secret_like (argument 4)
```
