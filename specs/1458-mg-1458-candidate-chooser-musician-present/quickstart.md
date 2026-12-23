# Quickstart: MG-1458
```
ctest --preset agent-ninja-release -R "^core\.variant\.binding_constraint_named$|^core\.variant_(jobs|distinct)$" -j 8 --timeout 900
```
Expected: >= 9 of 10 planted pairs name the planted kind first; 2 unconstrained pairs give the information text and no constraint; 2 different pairs give no entry; the existing variant tests pass unchanged.
