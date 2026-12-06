# Quickstart: paraphrase set (MG-713)

```powershell
python -I scripts/experiments/validity.py paraphrase check-set --self-test       # paraphrase set: OK
python -I scripts/experiments/validity.py paraphrase check-targets --self-test   # paraphrase targets: OK
python -I scripts/experiments/validity.py paraphrase check-typology --self-test  # paraphrase typology: OK
ctest --preset agent-ninja-release -R "governance.r6_paraphrase_(set|targets|typology)"   # 3 tests pass
```

Regenerate (only after an intended template change and a generator version bump):

```powershell
python -I scripts/experiments/validity.py paraphrase write
```
