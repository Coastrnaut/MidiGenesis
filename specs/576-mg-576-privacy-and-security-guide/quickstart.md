# Quickstart: validate MG-576

```powershell
python -I scripts/threat_check.py                                  # register + regenerated model, no STALE
python -I tests/scripts/test_threat_check.py                       # negative suite still passes
python -I scripts/guide_facts_check.py --guide privacy-security    # OK
python -I scripts/guide_facts_check.py --self-test                 # all defects detected (both guides)
python -I scripts/provider_privacy_check.py                        # unchanged OK
ctest --preset windows-msvc-release -R "^(governance|docs)\."
```

Red phase: the guide checker before the guide exists (exit 2) is saved to `.autonomy/evidence/MG-576/red-phase.log`.
