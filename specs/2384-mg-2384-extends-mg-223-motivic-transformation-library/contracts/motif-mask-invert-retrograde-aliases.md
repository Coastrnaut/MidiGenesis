# Contract: MG-2384 library functions (namespace mg::gen::motif)

```text
Result<Figure> maskFigure(const Figure& f, const std::vector<bool>& keep);
Result<Figure> invertFigure(const Figure& f, int axisDegree);   // axis -64..64
Result<Figure> retrogradeFigure(const Figure& f);

struct BuilderAlias { std::string alias, strategy, family; };
const std::vector<BuilderAlias>& builderAliases();
struct ResolvedBuilder { std::string strategy, family; };
Result<ResolvedBuilder> resolveBuilder(std::string_view word);
```

| Call | Success | Failures |
|------|---------|----------|
| maskFigure | kept notes unchanged, span unchanged | motif.invalid (bad figure, nothing kept), motif.bad_param (size), motif.locked |
| invertFigure | unlocked d -> 2a - d; timing unchanged | motif.invalid, motif.bad_param (axis) |
| retrogradeFigure | onset' = span - onset - duration, sorted | motif.invalid, motif.locked |
| resolveBuilder | strategy id + family; a catalogue id resolves to itself | motif.unknown_builder |

Not registered as strategies; `transformCatalog()` and the catalogue fixtures are unchanged.
