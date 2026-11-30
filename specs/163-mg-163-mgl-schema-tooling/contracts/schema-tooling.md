# Contract: MGL schema tooling (MG-163)

## Core (Qt-free)

| API | Contract |
|---|---|
| `Json mglJsonSchema()` / `std::string mglSchemaText()` | Deterministic; `sha256(mglSchemaText()) == kMglSchemaSha256`. |
| `std::vector<Diagnostic> validateJsonSchema(const Json& schema, const Json& value, std::size_t maxDiagnostics = 100)` | Subset validator (keywords listed in data-model); unknown keywords → `mgl.jsonschema.unsupported`; bounded recursion (schema steps ≤ 128). |
| `const std::vector<ModelExample>& modelExamples()` | ≥ 8 original canonical examples. |
| `std::string modelReference()` | `sha256 == kModelReferenceSha256`. |

Guarantees: every document `loadJson` accepts validates against the schema; schema-level invalid documents are rejected. The
schema is necessary, not sufficient: ranges, power-of-two denominators, references, title byte length and theory checks are
loader/semantic rules.

## CLI

| Command | Output | Exit |
|---|---|---|
| `midigenesis mgl schema [--out FILE]` | canonical schema JSON | 0, 2 (usage), 3 (write) |
| `midigenesis mgl examples [--out FILE]` | model reference Markdown | 0, 2, 3 |
