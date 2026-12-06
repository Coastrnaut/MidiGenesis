# Contract: construct planting (mg_core, include/midigenesis/analysis/transform_suite.h)

```
inline constexpr int kConstructLevels = 6;           // 0..5
inline constexpr int kConstructSuiteVersion = 1;
const std::vector<std::string>& constructNames();    // repetition, loop_form, motif_recurrence, pitch_order,
                                                     // onset_regularity, chord_fit, register_separation, dynamics, density
struct ConstructRequest { std::string songId; std::string construct; int level = 0; std::uint64_t seed = 0; };
Result<PlantResult> plantConstruct(const Composition& input, const ConstructRequest& request);
// errors construct.unknown, construct.bad_level; label as data-model.md
```

MG-287: `validity::degrade(c, seed)` == `plantConstruct(c, {"", "pitch_order", 5, seed}).value().output`.

Files: tests/r6/metamorphic/levels/manifest.json, frozen.json (data-model.md). Test program modes:
`r6_construct_levels_check <songs dir> <levels dir>` and `--write <songs dir> <levels dir>`.
