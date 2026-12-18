# Quickstart: check MG-3562

Build (slot root, through the build token): `cmake --build --preset agent-ninja-release`.

Run the planted case:

```text
ctest --preset agent-ninja-release -R "^cli\.compile_base_controllers_"
```

Expected: both tests pass and print `compile_base_controllers_check: OK`.

What the planted case does (see [the contract](contracts/compile-base-controllers.md)):

1. A plan with tracks Keys and Bass is compiled; the song gets controller 7 in bar 1 and controller 64 in bars 2-3 on Keys, a program change and a bend on Bass.
2. The plan is compiled over that song: one warning per track names exactly those controllers, counts and bars; the compiled song equals the compile over the same song without controllers.
3. A plan that writes the controller 7 event again with a PATCH: controller 7 is no longer named.
4. The Keys track locked: no warning for Keys.
5. `mgl compile PLAN --base SONG --out a.mid` and the same over the song without controllers: same bytes in both MIDI files; the warning only in the first run's output.
