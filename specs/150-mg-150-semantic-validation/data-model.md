# Data model: MG-150

| Entity | Fields | Rules |
|---|---|---|
| `SemanticOptions` | `registry` (`const gen::GeneratorRegistry*`, null = built-in) | read-only |
| `SymbolTable` | `sections`, `harmonies`, `themes`, `tracks` (name → index, first declaration), `trackOrder`, `themeOrder` (indices; dependencies first; members of cycles omitted) | |
| `SemanticResult` | `diagnostics`, `symbols` | `ok()` = no error diagnostics |
| helpers | `pitchToMidi(name)` → `Result<int>` (C4 = 60), `nearestName(word, candidates)` → optional suggestion | |
