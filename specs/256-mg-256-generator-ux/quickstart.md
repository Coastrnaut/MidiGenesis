# Quickstart: MG-256 generator UX

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "strategy_browser|cli.strategies|cli.preview|test_generator_browser"
build\windows-msvc\Release\midigenesis.exe strategies --search euclid --role drums
build\windows-msvc\Release\midigenesis.exe preview contour_arch --seed 3 --param density=2 --out $env:TEMP\arch.mid
```

Studio: View the "Generators" dock, type in the search box (Ctrl+F), select with the arrow keys, press Enter to
preview, Alt+K / Alt+B to keep candidates, Alt+A to apply (undo with Ctrl+Z), Alt+E to export.

Core-only: `ctest --preset windows-msvc-core-debug -R "core|catalog"` includes `core.strategy_browser`.

See [contracts/generator-ux.md](contracts/generator-ux.md) and [data-model.md](data-model.md).
