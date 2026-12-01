# Quickstart: MG-570

```powershell
python -I scripts/gate_evidence_check.py --self-test
python -I scripts/gate_evidence_check.py manifests                    # latest recorded gate, offline
python -I scripts/gate_evidence_check.py ctest-list --revision <sha> --out list.txt
python -I scripts/gate_evidence_check.py verify --manifest .autonomy/evidence/<ID>/<run>/manifest.json `
    --ctest-list list.txt --ci --out report.json
ctest --preset windows-msvc-release -R "gate_evidence"
```

Expected: self-test OK; `manifests` OK for a sound recorded gate; `verify` exits 0 only when the test lists match and
the hosted CI run of the same commit succeeded, otherwise exit 1 with one `REFUSED` line per finding.
