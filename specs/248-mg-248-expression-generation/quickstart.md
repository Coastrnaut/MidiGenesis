# Quickstart: validate MG-248

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_expression_generation|test_catalog|cli.catalog|baseline" --output-on-failure
```

Expected: maps and metric weights by hand; each expression rule recomputed from the base line reproduced from the
same stream, with note lifecycle (pitches, order, count) and global duration preserved, over 5 seeds x 5 contexts with
>= 2 distinct outputs; each property fails for the other strategies and the six named existing ones; typed errors;
catalog +6; baseline unchanged. Logs in `.autonomy/evidence/MG-248/`. See
[contracts/expression-generation-api.md](contracts/expression-generation-api.md) and [data-model.md](data-model.md).
