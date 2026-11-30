# Quickstart: MG-281

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "critic_guided|evol"
```

Expected: `test_critic_guided` passes: equal proposal counts per seed in both arms, identical repeated reports, locks unchanged, guided mean improvement above random on the reference fixture, real-provider section "not run" for offline and mock critiques.
