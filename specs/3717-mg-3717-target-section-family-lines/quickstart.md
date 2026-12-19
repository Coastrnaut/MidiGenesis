# Quickstart: MG-3717

```powershell
midigenesis target check v1.mgchart v4.mgchart --dialect funk --genre rnb --rules R.json             # family ... low in section ... lines
midigenesis target check v1.mgchart v4.mgchart --dialect funk --genre rnb --rules R.json --json      # v4.section_families, v4.low_sections
ctest --preset agent-ninja-release -R "cli\.target_section_lines|cli\.fault_check"
```
