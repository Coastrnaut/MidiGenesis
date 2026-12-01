# Quickstart: validate MG-575

```powershell
python -I scripts/guide_facts_check.py --guide ai-composer     # expect "guide facts ai-composer: OK (...)"
python -I scripts/guide_facts_check.py --self-test             # expect "guide facts selftest: all N defects detected"
python -I scripts/provider_privacy_check.py                    # unchanged, still OK
cmake --preset windows-msvc                                    # registers the new CTests
ctest --preset windows-msvc-release -R "^(governance|docs)\."  # includes docs.guide_ai_composer, docs.guide_facts_negative
```

Expected: all pass. Red phase (before the guide exists): the first command exits 2 (guide unreadable); recorded in
`.autonomy/evidence/MG-575/red-phase.log`.
