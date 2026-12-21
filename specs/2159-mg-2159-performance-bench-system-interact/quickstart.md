# Quickstart: MG-2159

Build and run the planted check (slot root, through the token wrappers):

```text
cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
ctest --preset agent-ninja-release -R "^backlog\.cap_0527\.ac01_" 
```

Expected: `declared_profile_check: OK`. It plants songs with style/genre/preset/explicit combinations (contract order)
and fails if the default is used when a declared style names a catalogue profile.
