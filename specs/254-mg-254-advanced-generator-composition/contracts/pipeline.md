# Contract: generator pipelines (MG-254)

## C++ (mg_core, `midigenesis/generators/pipeline.h`)

```cpp
Result<Pipeline> parsePipeline(const Json& doc);              // pipeline.bad_schema/bad_version/bad_param/...
Result<Pipeline> parsePipelineText(std::string_view text);    // + pipeline.bad_json
Status validatePipeline(const Pipeline& p, const GeneratorRegistry& reg);
Result<PipelineResult> runPipeline(const Pipeline& p, const Context& ctx, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Result<ApplyReport> applyPipeline(Composition& c, const Pipeline& p, const PipelineResult& r);  // transactional
Context contextFromComposition(const Composition& c);
Json pipelineResultJson(const PipelineResult& r);
```

Error messages name the stage (`stage 'bass': ...`).

## CLI

```
midigenesis pipeline FILE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--json]
```

- Without `--project` the catalog fixture context is used (D minor, 128 BPM, 4/4, i-VI-III-VII).
- With `--project` the project's context is used and outputs are applied (locks honoured); `--out` then writes the
  whole composition, else a MIDI file with one track per output layer.
- Prints one line per stage: `stage <id> op=<op> [strategy=<id> v<version>] notes=<n> sha256=<fp>` and
  `pipeline sha256=<fp>`; `--json` prints the provenance JSON instead.
- Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse (`pipeline.bad_json`), 5 validation, 6 run/apply failure; the error
  line contains `[pipeline.<code>]`.
