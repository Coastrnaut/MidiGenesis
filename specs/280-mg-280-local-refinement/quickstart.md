# Quickstart: MG-280

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_local_refinement|test_mutation_catalog|test_evolution" --output-on-failure
```

Expected: hill climbing and beam reach the exact known optimum; annealing at T0 = 0 equals hill climbing, and at
T0 > 0 it accepts a worsening move; the Pareto archive is non-dominated; outside-region and locked material are
identical in every returned state; typed errors for invalid settings. See [data-model.md](data-model.md).
