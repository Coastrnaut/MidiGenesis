# Contract: cell seed keys (mg::mgl, compiler.h)

- `enum class CellSeedKeys { Name, Position };` `const char* cellSeedKeysName(CellSeedKeys)` -> "name" | "position".
- `CompileOptions::cellSeedKeys` (default `Name`): `Name` leaves every compiled output byte-identical to before.
- With `Position`, renaming a track or a section (every use) gives identical notes for the same plan and seed.
- Either mode: a cell's draws depend only on its own key, so one cell's edit changes only that cell.
