# Quickstart: validate MG-577

```powershell
python -I scripts/guide_facts_check.py --guide developer-architecture   # OK
python -I scripts/guide_facts_check.py --self-test                      # all defects detected (three guides)
python -I scripts/arch_check.py                                         # unchanged, clean
python -I scripts/edit_paths_check.py                                   # unchanged, clean
ctest --preset windows-msvc-release -R "^(governance|docs)\."
```

Red phase: the checker before the guide entry exists (exit 2) in `.autonomy/evidence/MG-577/red-phase.log`.
