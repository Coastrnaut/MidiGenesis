# Contract: generator UX (MG-256)

## C++ (mg_core, `midigenesis/generators/strategy_browser.h`)

```cpp
std::vector<StrategyInfo> findStrategies(const GeneratorRegistry& reg, const StrategyQuery& q);
std::vector<std::string> strategyCategories(const GeneratorRegistry& reg);
Result<SeedPolicy> parseSeedPolicy(const std::string& name);
Result<Pipeline> previewPipeline(const PreviewRequest& r, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Result<StrategyPreview> previewStrategy(const PreviewRequest& r, const Context& ctx, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Composition previewComposition(const StrategyPreview& p, const Composition& base);
Result<std::map<std::string, std::uint64_t>> parsePins(const Json& doc, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Json pinsJson(const std::map<std::string, std::uint64_t>& pins);
```

## CLI

```
midigenesis strategies [--search TEXT] [--category C] [--role R] [--seed-policy P] [--include-disabled] [--pins FILE]
  -> "<id>\t<roles>\t<category>\t<seed policy>\t<name>[\tpinned=<seed>]" per strategy, then "<n> strategies"
midigenesis preview ID [--param k=v[,k=v]] [--seed N] [--pins FILE] [--role R] [--start-bar N] [--bars N] [--out FILE.mid]
  -> "preview <id> v<version> role=<role> seed=<seed> bars=<start>+<n> notes=<n> sha256=<fp>" and "wrote <file>" with --out
```

Exit codes: 2 usage, 3 I/O, 4 parse (pins JSON), 5 validation (unknown strategy, bad param, role, pins errors), 6 run.

## Studio

Dock `dockGenerators` ("Generators") holding `GeneratorBrowserPanel` (`generatorBrowser`). Object names:
`generatorSearch`, `generatorCategory`, `generatorRole`, `generatorSeedPolicy`, `generatorIncludeDisabled`,
`generatorTable`, `generatorDetails`, `generatorParams` (container), `generatorSeed`, `generatorPinSeed`,
`generatorPreviewRole`, `generatorTarget`, `generatorStartBar`, `generatorBars`, `generatorPreview`,
`generatorKeepA`, `generatorKeepB`, `generatorApply`, `generatorExport`, `generatorResetParams`, parameter boxes
`generatorParam_<name>`,
`generatorCompare`, `generatorStatus`.

Action keys are explicit panel shortcuts (Alt+P, Alt+K, Alt+B, Alt+A, Alt+E, Alt+R; Ctrl+F), shown in the button
labels and accessible descriptions; mnemonics are not used because they do not fire on every platform plugin.
