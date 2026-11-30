# Contract: `midigenesis/analysis/structure_adherence.h`

```cpp
Result<StructureAdherenceReport> evaluateStructureAdherence(const StructureRequest& request, const Composition& c);
StructureRequest structureRequestFromPlan(const ai::SongPlan& plan);
StructureRequest structureRequestFromCompose(const gen::ComposeRequest& request);
```

- Pure, deterministic, read-only.
- `metric_tool adherence <fixture>` prints JSON `{request, items:[{constraint, hard, satisfied, requested, actual, region:{section, startBar, endBar, startTick, endTick, track, noteIds}}], hardViolations, softViolations, score}` for a fixed request: one section request per composition section with bars = actual bars, energy 0.5, Bass required and Pad excluded in every section, plus song excluded pitch class 1 (C#) and song required role Lead.
