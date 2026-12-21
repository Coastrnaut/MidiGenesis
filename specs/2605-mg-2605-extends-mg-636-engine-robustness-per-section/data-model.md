# Data model: MG-2605

- **EngineFallback**: requested, used, code, message, attempts, **stage** ("validation" | "engine").
- **FamilyFallback**: track, section, requested, used, code, familyPick, **stage**.
- **refusalStage(code)**: "validation" when code begins with `registry.`, else "engine". Empty code -> "engine".
