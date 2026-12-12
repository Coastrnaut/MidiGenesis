# Quickstart: MG-1093

Build as in MG-1092's quickstart, then (test token):

```text
ctest --preset agent-ninja-release -R "^(core\.r8_reliability_paths_|governance\.r8_fault_map)" -j 8 --timeout 900
```

Expected: 6 path cases pass, or `paths_links`/`paths_root` show "Not Run" when link creation is not permitted; the
device-name and cut cases print their FINDING lines; the map check passes with R8F40-AC04 covered.
