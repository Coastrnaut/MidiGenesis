# Quickstart: MG-299

```powershell
# Documents only (what CTest runs on the live repository)
python -I scripts/distribution_check.py

# Automated tests
ctest --preset windows-msvc-release -R governance.distribution

# Real staged package (local evidence only, never published)
cmake --install build/windows-msvc --config Release --prefix build/stage-mg299
python -I scripts/check_package.py build/stage-mg299 --manifest build/stage-mg299-manifest.json
python -I scripts/sbom.py --package build/stage-mg299 --out build/stage-mg299.spdx.json
python -I scripts/distribution_check.py --manifest build/stage-mg299-manifest.json --sbom build/stage-mg299.spdx.json
```

Expected: exit 0; summary lists the open owner decisions and the clean-install claim as pending human validation.
Clean Windows Sandbox/VM procedure: `docs/licenses/packaging-review.md` (owner step).
