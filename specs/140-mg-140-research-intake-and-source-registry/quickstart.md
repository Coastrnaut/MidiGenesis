# Quickstart: validate MG-140

```powershell
python -I scripts/research_check.py                       # expect exit 0, >=40 sources, 165/165 covered
python -I tests/scripts/test_research_check.py            # unit + negative cases
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R governance --output-on-failure
```

Manual: open `docs/research/source-register.md`, look up any MG ID in the feature map, follow a DOI
link and confirm the citation.
