# Contract: engine fallback and limits (MG-636)

## Core API (include/midigenesis/generators/engine_limits.h, namespace mg::gen)

```cpp
struct EngineLimits { std::string id; TrackRole role; int minBars; int minSpan; int fixtureSpan;
                      std::string barsReason, spanReason; };
EngineLimits measureEngineLimits(const GeneratorRegistry& reg, const StrategyInfo& s);
std::vector<EngineLimits> measureCatalogLimits(const GeneratorRegistry& reg);  // reg.list(true) order
const std::vector<std::string>& fallbackChain(TrackRole role);
struct EngineFallback { std::string requested, used, code, message; std::vector<std::string> attempts; };
struct SectionRun { std::vector<Note> notes; std::optional<EngineFallback> fallback; };
// Ok with fallback unset when the requested engine succeeds (identical to reg.run). Never fails.
SectionRun runWithFallback(const GeneratorRegistry& reg, const std::string& engine, const StrategyInput& in,
                           const RandomStream& stream);
std::string describeFallback(const EngineFallback& f, const std::string& track, const std::string& section);
```

## MGL compile

- `CompileOptions::engineFallback` (bool, default true). False: unchanged `mgl.compile.engine_failed` error.
- True: on engine failure a warning
  `mgl.compile.engine_fallback: engine E failed for track T in section S ([code] message); section written by fallback engine F`
  or `...; no fallback engine could write the section (attempts), so it is left silent`, path `/tracks/i`, hint
  naming the measured minimums. The cell's source map origin is the fallback engine.

## Song engine

- `ComposeReport::fallbacks` (appended): `{track, section, EngineFallback}`; a note `describeFallback(...)` per entry, the
  same text as the MGL warning message (one shared formatter).
- `midigenesis generate` prints `fallback: <note>` per entry (no output change without fallbacks).

## CLI catalog

`midigenesis catalog ID` adds, after `param=` lines and before `fixture_sha256=`:
```
min_section_bars=N      (or "none")
min_register_span=N     (or "none"; 0 = register not used)
```

## Generated page

`docs/catalog/engine-limits.md`: method, fallback chains, then one row per engine
`| id | role | min bars | min register span | reason below |`. `catalog_tool limits-check <root>` prints
`engine_limits: N engines, report fresh` or fails.
